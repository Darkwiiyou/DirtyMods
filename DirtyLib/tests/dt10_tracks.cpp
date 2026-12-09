#include "../src/station.cpp"
#include <cassert>

using namespace dt10tracks;
bool closeTo(double a,double b,double tolerance=3e-5) { return std::abs(a-b)<tolerance; }

Pose rest(const Part& p) {
    Pose pose{};
    for (int k=0;k<3;++k) pose.axes[k][k]=1;
    pose.position[0]=p.side==0 ? 1.275 : -1.275;
    pose.position[1]=p.y;
    pose.position[2]=p.z;
    return pose;
}

void checkPhases() {
    int shoes=0,wheels=0;
    for (auto& p:parts) {
        if (p.kind==Fixed) continue;
        if (p.kind==Wheel) ++wheels; else ++shoes;
        for (double travel: {0.,pitch,-pitch,std::end(path)[-1].distance,713.742,-713.742}) {
            auto pose=rest(p);
            applyMotion(pose,motion(p,travel));
            if (p.kind==Wheel) {
                assert(closeTo(pose.axes[1][2],std::sin(travel/p.phaseOrRadius)));
                assert(pose.position[1]==p.y && pose.position[2]==p.z);
            } else {
                auto target=pointAt(p.phaseOrRadius-travel);
                assert(closeTo(pose.position[1],target.y) && closeTo(pose.position[2],target.z));
                if (travel==pitch || travel==-pitch) {
                    bool found=false;
                    for (auto& other:parts) if (other.kind==Shoe && other.side==p.side &&
                        closeTo(other.z,target.z) && closeTo(other.y,target.y)) found=true;
                    assert(found);
                }
            }
            assert(closeTo(pose.axes[1][1]*pose.axes[2][2]-pose.axes[1][2]*pose.axes[2][1],1));
        }
    }
    assert(shoes==92 && wheels==24);
}

template<class T> T& field(char* ptr,int offset) {return *reinterpret_cast<T*>(ptr+offset);}
void drawFixture() {
    alignas(32) char machine[0x1150]{}, def[0xc80]{}, resource[64]{}, chassis[128]{}, vm[256]{};
    alignas(16) char control[0xb0]{};
    GameString& marker=field<GameString>(control,0);
    char label[]="mj_r8_tracks";
    marker.data=label;
    marker.length=strlen(label);
    field<Vector<char>>(def,0x520)={control,control+sizeof(control),control+sizeof(control)};
    field<const char*>(machine,0x1048)=def;
    field<const char*>(machine,0x588)=resource;
    field<const char*>(machine,0x1058)=chassis;
    field<const char*>(machine,0x1060)=chassis+sizeof(chassis);
    field<const char*>(machine,0x10e0)=vm;
    field<int>(machine,0x102c)=42;
    field<Pose>(chassis,0x20)=rest(parts[0]);

    std::vector<Primitive> primitives(primitiveCount);
    std::vector<Draw> baseline(primitiveCount+2);
    for (int i=0;i<primitiveCount;++i) {
        auto& draw=baseline[i+1];
        int node=i%std::size(parts);
        primitives[i].node=node;
        draw.pose=rest(parts[node]);
        draw.category=3;
        draw.mesh=42;
        draw.primitive=uint16_t(i);
    }
    baseline.front()=baseline[15];
    baseline.back()=baseline[16];
    baseline.back().mesh=83;
    field<Vector<Primitive>>(resource,0x18)={primitives.data(),primitives.data()+primitives.size(),primitives.data()+primitives.size()};
    auto frame=[&](double time,float left,float right,double leftDistance,double rightDistance,bool enabled=true) {
        auto rows=baseline;
        Vector<Draw> list{rows.data(),rows.data()+rows.size(),rows.data()+rows.size()};
        field<double>(vm,0x38)=time;
        field<float>(machine,0x10c4)=left;
        field<float>(machine,0x10c8)=right;
        animate(machine,list,1);
        for (int i=0;i<primitiveCount;++i) {
            auto expected=baseline[i+1];
            auto& p=parts[primitives[i].node];
            if (enabled) applyMotion(expected.pose,motion(p,p.side==0 ? leftDistance : rightDistance));
            assert(memcmp(&expected,&rows[i+1],sizeof(Draw))==0);
        }
        assert(memcmp(&rows.front(),&baseline.front(),sizeof(Draw))==0);
        assert(memcmp(&rows.back(),&baseline.back(),sizeof(Draw))==0);
    };
    frame(0,0,0,0,0);
    frame(.25,2,2,.5,.5);
    frame(.25,2,2,.5,.5);
    frame(.5,-2,-2,0,0);
    frame(.75,2,-2,.5,-.5);
    frame(1,0,0,.5,-.5);
    frame(1.25,0,2,.5,0);
    frame(0,0,0,0,0); // new site or clock reset
    marker.length=0;
    frame(.25,2,-2,0,0,false);
}

void independentCopies() {
    Travel a{}, b{};
    char first{},second{};
    float stopped[2]{};
    auto pose=rest(parts[0]);
    advance(a,&first,nullptr,1,pose,0,stopped,1);
    advance(b,&second,nullptr,2,pose,0,stopped,2);
    double yaw=.2;
    pose.axes[2][0]=float(std::sin(yaw));
    pose.axes[2][2]=float(std::cos(yaw));
    advance(a,&first,nullptr,1,pose,0,stopped,3);
    assert(closeTo(a.meters[0],-1.275*yaw) && closeTo(a.meters[1],1.275*yaw));
    assert(b.meters[0]==0 && b.meters[1]==0);
    pose.position[2]+=200;
    advance(a,&first,nullptr,1,pose,0,stopped,4);
    assert(closeTo(a.meters[0],-1.275*yaw));
}
static uintptr_t observedOwner;
static void inspectOwner(DirtyModelNode* nodes,int count,const DirtyModelPose*,int){
    assert(count==1 && nodes[0].drawn);
    observedOwner=DirtyLib_ModelPoseOwner();
}
void checkDrawOwner(){
    alignas(32) char first[0x1150]{},second[0x1150]{},resource[64]{},node[80]{};
    char label[]="fixture";
    auto& marker=field<GameString>(node,0);
    marker.data=label;marker.length=strlen(label);
    Primitive primitive{};
    Draw row{};row.category=3;row.mesh=42;
    field<Vector<char>>(resource,0)={node,node+80,node+80};
    field<Vector<Primitive>>(resource,0x18)={&primitive,&primitive+1,&primitive+1};
    Vector<Draw> draws{&row,&row+1,&row+1};
    assert(observe(1,1,1,0,label,inspectOwner));
    for(auto machine:{first,second,first}){
        field<const char*>(machine,0x588)=resource;
        field<int>(machine,0x102c)=42;
        assert(!DirtyLib_ModelPoseOwner());
        poseModels(machine,draws,0);
        assert(observedOwner==reinterpret_cast<uintptr_t>(machine));
        assert(!DirtyLib_ModelPoseOwner());
    }
}
int main() {
    checkDrawOwner();
    checkPhases();
    drawFixture();
    independentCopies();
    puts("DT10: 92 shoes and 24 wheels, pitch, wrap, forward, reverse, pivot, pause, one belt stopped, instance isolation, copy odometry and untouched foreign draws passed.");
}
