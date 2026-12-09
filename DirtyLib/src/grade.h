// Dirt Town 27267753. Supply the DT10's unbound grade sensor axes from the
// same live grade surfaces used by the crawler dozer. No state survives a site.
struct LeverName { size_t length; const char* data; };
using ControlValue = bool(*)(const char*, const LeverName*, double*, bool*);
ControlValue originalControl;

// A short lease keeps an unseated or unloaded vehicle out of the HUD.
std::atomic<ULONGLONG> gradePulse{0};
std::atomic<ULONGLONG> toggleRequest{0};
struct GradeSensor { int area; bool slope; bool nearest; int display; };
bool gradeSensor(std::string_view name, GradeSensor& sensor) {
    if (name=="mj_hud_manual" || name=="mj_hud_hold") {
        sensor = {-1,false,false,name=="mj_hud_hold" ? 2 : 1};
        return true;
    }
    if (name=="mj_grade_nearest") { sensor={-1,false,true}; return true; }
    if (name.empty() || name.back()<'0' || name.back()>'7') return false;
    int area=name.back()-'0';
    name.remove_suffix(1);
    if (name!="mj_grade_height" && name!="mj_grade_slope") return false;
    sensor={area,name=="mj_grade_slope",false};
    return true;
}

bool siteHasDT10(const char* site, const char* machine) {
    const auto& machines = *reinterpret_cast<const Vector<const char*>*>(site + 0x15750);
    const auto& classes = *reinterpret_cast<const Vector<GameString*>*>(site + 0x15768);
    if (!machines.begin || !classes.begin) return false;
    auto count = machines.end - machines.begin;
    auto classCount = classes.end - classes.begin;
    if (count < 1 || count > 1024 || classCount < 1 || classCount > 1024) return false;
    for (ptrdiff_t i = 0; i < std::min(count, classCount); ++i) {
        if (machines.begin[i] == machine)
            return classes.begin[i] && matches(*classes.begin[i], "dozer_dt10");
    }
    return false;
}

struct GradePose { double position[3], com[3], right[3], up[3], forward[3], other[7]; };
float sampleGrade(const char* site, const GradePose& pose, const GradeSensor& sensor);

float gradeReading(const char* host, const char* machine, float nativeValue, const GradeSensor& sensor) {
    auto physics = *reinterpret_cast<const char* const*>(host + 0x10);
    if (!physics) return 0;
    auto site = physics - 0x49e0;
    if (!siteHasDT10(site, machine)) return nativeValue;
    if (sensor.display) {
        const auto& roster=*reinterpret_cast<const Vector<const char*>*>(site+0x15750);
        const int controlled=*reinterpret_cast<const int*>(site+0x15b3c);
        if (controlled<0 || controlled>=roster.end-roster.begin || roster.begin[controlled]!=machine) return 0;
        auto now=GetTickCount64();
        auto previous=gradePulse.exchange((now<<2) | sensor.display);
        auto request=toggleRequest.exchange(0);
        return previous && now-(previous>>2)<400 && request && now-request<400 ? 1.f : 0.f;
    }
    auto& bodies = *reinterpret_cast<const Vector<char>*>(machine + 0x1058);
    if (!bodies.begin || bodies.end - bodies.begin != 4 * 128) return 0;

    // Same body pose as blade:com(), :right(), :up(), :forward() in Luau.
    alignas(32) GradePose pose{};
    using BodyPose = GradePose*(*)(GradePose*, const char*, int);
    reinterpret_cast<BodyPose>(image + 0x19b300)(&pose, host, 3);
    return sampleGrade(site, pose, sensor);
}

float sampleGrade(const char* site, const GradePose& pose, const GradeSensor& sensor) {
    double edge[3];
    for (int i = 0; i < 3; ++i)
        edge[i] = pose.com[i] - 1.05 * pose.up[i] + 0.25 * pose.forward[i];
    if (sensor.nearest) {
        using Nearest = int(*)(const char*, float, float);
        int area = reinterpret_cast<Nearest>(image + 0x10cba10)(site, float(edge[0]), float(edge[2]));
        return area >= 0 && area < 8 ? (area + 1) / 8.f : 0.f;
    }
    using Surface = bool(*)(const char*, int, float, float, float*, float*, float*);
    float y{}, dx{}, dz{};
    if (!reinterpret_cast<Surface>(image + 0xc2e650)(site, sensor.area, float(edge[0]), float(edge[2]), &y, &dx, &dz) ||
        !std::isfinite(y) || !std::isfinite(dx) || !std::isfinite(dz)) return 0;
    if (sensor.slope) {
        double axisX = pose.up[1] * pose.forward[2] - pose.up[2] * pose.forward[1];
        double axisZ = pose.up[0] * pose.forward[1] - pose.up[1] * pose.forward[0];
        return std::clamp(float(dx * axisX + dz * axisZ), -1.f, 1.f);
    }
    return 0.5f + std::clamp(float(y - edge[1]), -7.9f, 7.9f) / 16.f;
}

bool customAxis(const char* host,const char* machine,const char* axisId,float* result) {
    auto physics=*reinterpret_cast<const char* const*>(host+0x10);
    if(!physics) return false;
    auto site=physics-0x49e0;
    auto machines=*reinterpret_cast<const Vector<const char*>*>(site+0x15750);
    auto classes=*reinterpret_cast<const Vector<GameString*>*>(site+0x15768);
    if(!machines.begin || !classes.begin) return false;
    auto count=machines.end-machines.begin;
    if(count<=0 || count>1024 || classes.end-classes.begin!=count) return false;
    auto found=std::find(machines.begin,machines.end,machine);
    if(found==machines.end) return false;
    auto type=classes.begin[found-machines.begin];
    if(!type || !type->data || type->length>80) return false;
    if(dirtyvehicles::value(site,found-machines.begin,machine,axisId,result))return true;
    std::lock_guard guard(registryLock);
    auto entry=axes.find({std::string(type->data,type->length),axisId});
    if(entry==axes.end())return false;
    *result=entry->second.value;
    return true;
}

// machine.lever now resolves a string view and returns a double plus a toggle flag.
// Keep the engine's lookup and its missing-name and toggle semantics for every caller.
bool dt10ControlValue(const char* host,const LeverName* name,double* value,bool* toggle) {
    if(!originalControl(host,name,value,toggle)) return false;
    if (*toggle || !name->data || !name->length || name->length>80) return true;
    __try {
        auto machine=*reinterpret_cast<const char* const*>(host+8);
        char axisId[81]{};
        memcpy(axisId,name->data,name->length);
        if(strlen(axisId)!=name->length) return true;
        float result;
        if(axesActive && customAxis(host,machine,axisId,&result)) *value=result;
        else if(gradeWanted) {
            GradeSensor sensor{};
            if(gradeSensor(axisId,sensor)) *value=gradeReading(host,machine,float(*value),sensor);
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    return true;
}

bool installGradeSensors() {
    auto slot = reinterpret_cast<void**>(image + 0x1ba0a80);
    originalControl = reinterpret_cast<ControlValue>(image + 0x19c5c0);
    if (*slot != reinterpret_cast<void*>(originalControl)) return false;
    DWORD oldProtection{};
    if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &oldProtection)) return false;
    auto previous = InterlockedCompareExchangePointer(slot, reinterpret_cast<void*>(&dt10ControlValue),
                                                       reinterpret_cast<void*>(originalControl));
    DWORD unused{};
    VirtualProtect(slot, sizeof(*slot), oldProtection, &unused);
    return previous == reinterpret_cast<void*>(originalControl);
}
