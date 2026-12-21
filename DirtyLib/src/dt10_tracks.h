// Shared vehicle draw records for 27267753 and 27397682. Only 27267753 uses the DT10 rig.
namespace dt10tracks {
enum Kind { Fixed, Shoe, Wheel };
struct Part { Kind kind; int side; double phaseOrRadius, z, y; };
struct PathPoint { double distance, z, y; };
#include "dt10_rig.inc"

struct Pose {
    float axes[4][4];
    double position[4];
};
struct Draw {
    Pose pose;
    float color[3];
    int category;
    char flags[8];
    uint16_t mesh, primitive;
    char material[0x120-0x7c];
};
struct Primitive { int node; char material[40]; };
static_assert(sizeof(Draw)==0x120 && offsetof(Draw,category)==0x6c && offsetof(Draw,mesh)==0x78 &&
              offsetof(Draw,primitive)==0x7a && sizeof(Primitive)==44);

PathPoint pointAt(double phase) {
    double length = std::end(path)[-1].distance;
    phase = std::fmod(phase, length);
    if (phase < 0) phase += length;
    auto next = std::upper_bound(std::begin(path)+1, std::end(path)-1, phase,
        [](double d, const PathPoint& p) { return d < p.distance; });
    auto& a = next[-1];
    double f = (phase-a.distance)/(next->distance-a.distance);
    return {phase, a.z+f*(next->z-a.z), a.y+f*(next->y-a.y)};
}

double tangent(double phase) {
    auto a = pointAt(phase-pitch/2), b = pointAt(phase+pitch/2);
    return std::atan2(a.y-b.y,b.z-a.z);
}

struct Motion { double dy, dz, c, s; };
Motion motion(const Part& p, double travel) {
    if (p.kind == Fixed || travel == 0) return {0,0,1,0};
    double dz=0, dy=0, angle;
    if (p.kind == Wheel) {
        angle = travel / p.phaseOrRadius;
    } else {
        double phase = p.phaseOrRadius-travel;
        auto next = pointAt(phase);
        dz = next.z-p.z;
        dy = next.y-p.y;
        angle = tangent(phase)-tangent(p.phaseOrRadius);
    }
    return {dy,dz,std::cos(angle),std::sin(angle)};
}
void applyMotion(Pose& pose, const Motion& motion) {
    for (int axis=0; axis<3; ++axis) {
        double y=pose.axes[1][axis], z=pose.axes[2][axis];
        pose.position[axis] += y*motion.dy+z*motion.dz;
        pose.axes[1][axis] = float(motion.c*y+motion.s*z);
        pose.axes[2][axis] = float(motion.c*z-motion.s*y);
    }
}

struct Travel {
    const char* machine{};
    const char* vm{};
    uint32_t body{};
    uint64_t seen{};
    double time{}, meters[2]{};
    Pose previous{};
};

// One history per machine. An empty VM (e.g. a distant copy) can still roll
// from the signed travel of each gauge point. Repeated passes add zero.
void advance(Travel& state, const char* machine, const char* vm, uint32_t body,
             const Pose& pose, double time, const float* speed, uint64_t serial) {
    if (state.machine!=machine || state.vm!=vm || state.body!=body || time<state.time) {
        state = {};
        state.machine=machine;
        state.vm=vm;
        state.body=body;
    } else {
        double center=0, distance2=0, sinYaw=0, cosYaw=0, forward2=0;
        for (int k=0; k<3; ++k) {
            double delta=pose.position[k]-state.previous.position[k];
            double forward=pose.axes[2][k]+state.previous.axes[2][k];
            center+=delta*forward;
            forward2+=forward*forward;
            distance2+=delta*delta;
            sinYaw+=pose.axes[2][k]*state.previous.axes[0][k];
            cosYaw+=pose.axes[2][k]*state.previous.axes[2][k];
        }
        double dt=time-state.time;
        bool timed=vm && dt>=0 && dt<=0.5 && std::isfinite(speed[0]) && std::isfinite(speed[1]);
        if (distance2<64 && forward2>1 && cosYaw>0) {
            center/=std::sqrt(forward2);
            double turn=1.275*std::atan2(sinYaw,cosYaw);
            for (int i=0; i<2; ++i)
                state.meters[i]+=timed ? speed[i]*dt : (i==0 ? center-turn : center+turn);
        }
    }
    state.previous=pose;
    state.seen=serial;
    state.time=time;
}

bool marked(const char* definition) {
    if (!definition) return false;
    auto rows=*reinterpret_cast<const Vector<char>*>(definition+0x520);
    if (!rows.begin || rows.end<=rows.begin || rows.end-rows.begin>256*0xb0 ||
        (rows.end-rows.begin)%0xb0) return false;
    return matches(*reinterpret_cast<const GameString*>(rows.end-0xb0),"mj_r8_tracks");
}

using NativeDraw = uintptr_t(*)(const char*, Vector<Draw>*, bool);
NativeDraw original;
void animate(const char* machine, Vector<Draw>& draws, size_t first) {
    auto def=*reinterpret_cast<const char* const*>(machine+0x1048);
    if (!marked(def) || !draws.begin || size_t(draws.end-draws.begin)<=first) return;
    auto mesh=*reinterpret_cast<const int*>(machine+0x102c);
    auto resource=*reinterpret_cast<const char* const*>(machine+0x588);
    auto body=*reinterpret_cast<const char* const*>(machine+0x1058);
    if (mesh<0 || mesh>65535 || !resource || !body ||
        body==*reinterpret_cast<const char* const*>(machine+0x1060)) return;
    auto primitives=*reinterpret_cast<const Vector<Primitive>*>(resource+0x18);
    if (!primitives.begin || primitives.end-primitives.begin!=primitiveCount) return;
    auto vm=*reinterpret_cast<const char* const*>(machine+0x10e0);
    double now=vm ? *reinterpret_cast<const double*>(vm+0x38) : 0;
    if (!std::isfinite(now)) return;
    const auto& pose=*reinterpret_cast<const Pose*>(body+0x20);
    double meters[2];
    {
        static std::mutex lock;
        static Travel vehicles[128]{};
        static uint64_t serial{};
        std::lock_guard guard(lock);
        auto state=std::find_if(std::begin(vehicles),std::end(vehicles),
            [machine](const Travel& t){return t.machine==machine;});
        if (state==std::end(vehicles))
            state=std::min_element(std::begin(vehicles),std::end(vehicles),
                [](const Travel& a,const Travel& b){return a.seen<b.seen;});
        advance(*state,machine,vm,*reinterpret_cast<const uint32_t*>(body),pose,now,
                reinterpret_cast<const float*>(machine+0x10c4),++serial);
        std::copy_n(state->meters,2,meters);
    }
    Motion movements[std::size(parts)];
    bool ready[std::size(parts)]{};
    for (auto row=draws.begin+first; row!=draws.end; ++row) {
        if (row->category!=3 || row->mesh!=mesh || row->primitive>=primitiveCount) continue;
        int node=primitives.begin[row->primitive].node;
        if (node<0 || size_t(node)>=std::size(parts)) continue;
        auto& part=parts[node];
        if (part.kind==Fixed || meters[part.side]==0) continue;
        if (!ready[node]) {
            movements[node]=motion(part,meters[part.side]);
            ready[node]=true;
        }
        applyMotion(row->pose,movements[node]);
    }
}

// Read the current instance's native records after the engine draws it. The
// client receives a copy per node and can only adjust its own model's poses.
struct ModelObserver {
    int nodes, primitives, marker;
    char name[33];
    DirtyModelPoseCallback callback;
};
inline thread_local uintptr_t drawingOwner=0;
inline ModelObserver observers[16]{};
inline std::atomic<int> observerCount{};
inline std::mutex observerMutex;

bool profileAvailable() {
    return dirtyvehicles::staging && dirtyvehicles::currentProfile() &&
           game::staging3::siteEnabled && site3::poseEnabled;
}
bool install();

int observe(uint32_t abi, int nodes, int primitives, int marker, const char* name, DirtyModelPoseCallback callback) {
    if (abi!=1 || nodes<1 || nodes>512 || primitives<1 || marker<0 || marker>=nodes ||
        !name || !*name || std::strlen(name)>32 || !callback) return 0;
    if (dirtycore::candidate && primitives>65536) return 0;
    std::lock_guard guard(observerMutex);
    int size=observerCount.load();
    for (int i=0;i<size;++i) {
        auto& o=observers[i];
        if (o.nodes==nodes && o.primitives==primitives && o.marker==marker && !std::strcmp(o.name,name))
            return o.callback==callback;
    }
    if (size==std::size(observers)) return 0;
    if (dirtycore::candidate) {
        if (dirtyvehicles::poseProvider<0) return 0;
        if (!dirtyvehicles::poseProvider) {
            // The cab and draw slots share a page. Serialize protection changes.
            std::lock_guard page(machineryadapter::mutex);
            const bool ok=install();
            dirtyvehicles::poseProvider=ok?1:-1;
            Log("Staging3 model poses: %s",ok?"ready":"draw slot unavailable");
            if (!ok) return 0;
        }
        // Registration lasts for the process. Keep the callback's code loaded.
        HMODULE module{};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(callback),&module)) return 0;
    }
    ModelObserver o{nodes,primitives,marker,{},callback};
    std::strcpy(o.name,name);
    observers[size]=o;
    observerCount.store(size+1);
    return 1;
}

void applyProfilePose(Pose& draw,const DirtyModelPose& pose) {
    // The renderer writes three axes and a position. Leave spare lanes alone.
    for (int i=0;i<3;++i) {
        if (!std::isfinite(pose.position[i])) return;
        for (int j=0;j<3;++j) if (!std::isfinite(pose.axes[i][j])) return;
    }
    for (int i=0;i<3;++i) std::copy_n(pose.axes[i],3,draw.axes[i]);
    std::copy_n(pose.position,3,draw.position);
}

void poseModels(const char* machine, Vector<Draw>& draws, size_t first) {
    int count=observerCount.load();
    if (!count || !draws.begin || size_t(draws.end-draws.begin)<=first) return;
    const bool counted=dirtyvehicles::currentProfile() && stationStaging3.counted;
    auto resource=*reinterpret_cast<const char* const*>(machine+(counted?0x5b8:0x588));
    if (!resource) return;
    auto nodes=*reinterpret_cast<const Vector<char>*>(resource);
    auto prims=*reinterpret_cast<const Vector<Primitive>*>(resource+0x18);
    const bool profile=dirtyvehicles::currentProfile();
    const int mesh=*reinterpret_cast<const int*>(machine+(profile?site3::meshId:0x102c));
    if (!game::NormalizeArray(nodes,counted,80) || !game::NormalizeArray(prims,counted,sizeof(Primitive)) ||
        !nodes.begin || !prims.begin || mesh<0 || mesh>65535 ||
        !validRange(nodes,512*80) || !validRange(prims,65536)) return;
    for (int i=0;i<count;++i) {
        const auto& o=observers[i];
        if (nodes.end-nodes.begin!=80*o.nodes || prims.end-prims.begin!=o.primitives ||
            !matches(*reinterpret_cast<const GameString*>(nodes.begin+80*o.marker),o.name)) continue;
        DirtyModelNode visible[512]{};
        bool any=false;
        static_assert(sizeof(Pose)==sizeof(DirtyModelPose));
        auto nodeFor=[&](const Draw& r) {
            return r.category==3 && r.mesh==mesh && r.primitive<o.primitives ? prims.begin[r.primitive].node : -1;
        };
        for (auto r=draws.begin+first;r!=draws.end;++r) {
            int node=nodeFor(*r);
            if (node<0 || node>=o.nodes) continue;
            any=true;
            visible[node].drawn=1;
            std::memcpy(&visible[node].pose,&r->pose,sizeof(Pose));
        }
        if (!any) continue;
        auto stations=*reinterpret_cast<const Vector<Pose>*>(machine+0xf8);
        DirtyModelPose wheelPoses[64];
        int wheels=0;
        if (game::NormalizeArray(stations,counted,sizeof(Pose)) && stations.begin && validRange(stations,64)) {
            wheels=int(stations.end-stations.begin);
            std::memcpy(wheelPoses,stations.begin,wheels*sizeof(DirtyModelPose));
        }
        {
            struct RestoreOwner {
                uintptr_t previous=drawingOwner;
                ~RestoreOwner(){ drawingOwner=previous; }
            } restore;
            drawingOwner=reinterpret_cast<uintptr_t>(machine);
            o.callback(visible,o.nodes,wheels ? wheelPoses : nullptr,wheels);
        }
        for (auto r=draws.begin+first;r!=draws.end;++r) {
            int node=nodeFor(*r);
            if (node<0 || node>=o.nodes || !visible[node].drawn || !visible[node].changed) continue;
            const auto& pose=visible[node].pose;
            if (profile) applyProfilePose(r->pose,pose);
            else std::memcpy(&r->pose,&pose,sizeof(Pose));
        }
    }
}

uintptr_t collect(const char* machine,Vector<Draw>* draws,bool alternate) {
    const bool profile=dirtyvehicles::currentProfile();
    Vector<Draw> view{};
    if ((profile && alternate) || !decodeRows(draws,SIZE_MAX,view))
        return original(machine,draws,alternate);
    // The game can reallocate this vector while it appends the machine.
    size_t first=view.begin ? size_t(view.end-view.begin) : 0;
    auto result=original(machine,draws,alternate);
    if (!decodeRows(draws,SIZE_MAX,view)) return result;
    if (!profile && !alternate) animate(machine,view,first);
    poseModels(machine,view,first);
    return result;
}

bool install() {
    const bool profile=dirtyvehicles::currentProfile();
    auto slot=reinterpret_cast<void**>(image+(profile?site3::drawSlot:0x1d7d368));
    original=reinterpret_cast<NativeDraw>(image+(profile?site3::draw:0x1ad7e0));
    if (*slot!=reinterpret_cast<void*>(original)) return false;
    DWORD protection{}, unused{};
    if (!VirtualProtect(slot,sizeof(*slot),PAGE_READWRITE,&protection)) return false;
    auto before=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&collect),
                                                   reinterpret_cast<void*>(original));
    VirtualProtect(slot,sizeof(*slot),protection,&unused);
    return before==reinterpret_cast<void*>(original);
}
}
