// Two neighboring Valley rocks (site slots 1260 and 1261), their captured world
// transforms, half extents, collision planes and vertices. Native calls are stand-ins.
#include "../src/features/rock_world.h"
#include <array>
#include <vector>
#include <cstdio>
#include <cassert>
#include <cstring>
using namespace rocks;
namespace game {
bool CopyIn(uintptr_t a,void* out,size_t bytes) { std::memcpy(out,reinterpret_cast<const void*>(a),bytes);return true; }
bool GroundHeight(double x,double,float& y) { y=float(12+0.3*x);return true; }
bool MapRect(double& x,double& z,double& X,double& Z){ x=-224;z=-648;X=456;Z=280;return true; }
}
namespace {
#include "../src/staging_27212622.h"
#include "../src/staging_27236198.h"
#include "../src/staging_27267753.h"
#include "../src/staging_27290801.h"

struct Slot { Rock rock{}; unsigned char rest[World::stride-sizeof(Rock)]{}; };
static_assert(sizeof(Slot)==World::stride);
std::vector<Slot> slots;
Span registry{},queue{};
Pose poses[3]{};
Points points[3]{};
Planes planes[3]{};
int placed=0,synced=0,contacts=0,crushed=0;
bool held=false;
uint64_t keys[3];
void refresh() {
    auto base=reinterpret_cast<uintptr_t>(slots.data());
    registry={base,base+slots.size()*sizeof(Slot),base+slots.capacity()*sizeof(Slot)};
}
int findKey(uintptr_t,uint64_t key) {
    for (int i=0;i<int(slots.size());++i) if (slots[i].rock.key==key) return i;
    return -1;
}
void erase(uintptr_t,size_t index) { slots.erase(slots.begin()+index);refresh(); }
World setup() {
    FILE* f=std::fopen("tests/valley-rock-pair.bin","rb");assert(f);
    slots.resize(3);
    auto get=[&](void* dst,size_t n){assert(std::fread(dst,1,n,f)==n);};
    for (int i=0;i<3;++i) {
        if (i==2) {
            assert(std::fgetc(f)==EOF); std::fclose(f);
            f=std::fopen("tests/valley-resting-rock.bin","rb"); assert(f);
        }
        Rock& r=slots[i].rock;r.body=r.shape=i;
        get(&r.key,8);keys[i]=r.key;get(poses[i].origin,24);get(r.half,12);
        for (auto& axis:poses[i].axis) get(axis,12);
        get(&planes[i].count,4);assert(planes[i].count>=4&&planes[i].count<=64);
        get(planes[i].face,planes[i].count*16);
        points[i].count=27;get(points[i].point,27*16);
        if (i==2) {
            get(&r.savedRotation,16);
            std::memcpy(r.savedOrigin,poses[i].origin,24);
        }
    }
    assert(std::fgetc(f)==EOF);std::fclose(f);refresh();
    World w{};
    w.registry=reinterpret_cast<uintptr_t>(&registry);w.queue=reinterpret_cast<uintptr_t>(&queue);
    w.find=findKey;w.remove=erase;
    w.pose=[](Pose* out,uintptr_t,int id){*out=poses[id];return out;};
    w.shapePlanes=[](Planes* out,int id,const float*,const float*){*out=planes[id];return out;};
    w.shapePoints=[](Points* out,int id,const float*,const Span*){*out=points[id];return out;};
    w.place=[](uintptr_t,uintptr_t record,const double* pos,const float* q){
        // Apply the orientation as the native setter would. A zero or inverted
        // quaternion must not pass by leaving the old axes in place.
        assert(std::abs(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]-1)<1e-5);
        int id=reinterpret_cast<Rock*>(record)->body;std::memcpy(poses[id].origin,pos,32);
        DirectX::XMFLOAT4X4 m;
        DirectX::XMStoreFloat4x4(&m,DirectX::XMMatrixRotationQuaternion(DirectX::XMVectorSet(q[0],q[1],q[2],q[3])));
        std::memcpy(poses[id].axis,m.m,sizeof(poses[id].axis)); ++placed;
    };
    w.sync=[](uintptr_t,uintptr_t){++synced;};
    w.contacts=[](uintptr_t,uintptr_t,const Pose*){++contacts;};
    w.held=[](uintptr_t,int){return held;};
    w.crush=[](uintptr_t,const double* pos,const Crush* options){
        int id=-1;
        for (size_t i=0;i<slots.size();++i)
            if (std::memcmp(pos,poses[slots[i].rock.body].origin,24)==0) { assert(id<0);id=int(i); }
        assert(id>=0 && options->jaw && options->fragments && options->pieces==3);
        erase(0,id);++crushed;queue={0x1000,0x1000+3*0x4e0,0x1000+3*0x4e0};
    };
    return w;
}
}
void checkStagingAttachments(const game::Build& build, uintptr_t chainTable, uintptr_t beltSlot) {
    std::vector<unsigned char> session(beltSlot + sizeof(int));
    alignas(16) std::array<unsigned char, 2 * 0x420> chains{};
    const uintptr_t address=reinterpret_cast<uintptr_t>(session.data());
    const uintptr_t start=reinterpret_cast<uintptr_t>(chains.data());
    uintptr_t table[]={start,start+chains.size(),start+chains.size()};
    std::memcpy(session.data()+chainTable,table,sizeof(table));
    const int belt=12, target=22;
    std::memcpy(session.data()+beltSlot,&belt,sizeof(belt));
    assert(placement::bodyAttached(address,belt,build));
    assert(!placement::bodyAttached(address,target,build));
    for (size_t end : {size_t(0),size_t(0x420+0x60)}) {
        chains[end]=2;
        std::memcpy(chains.data()+end+0x30,&target,sizeof(target));
        assert(placement::bodyAttached(address,target,build));
        chains[end]=1;
        assert(!placement::bodyAttached(address,target,build));
    }
    table[1]--;
    std::memcpy(session.data()+chainTable,table,sizeof(table));
    assert(placement::bodyAttached(address,target,build));
    assert(placement::bodyAttached(address,target,game::Build{}));
}

int main() {
    checkStagingAttachments(kStaging27267753,0x110D0,0x1146C);
    checkStagingAttachments(kStaging27290801,0x110F0,0x1148C);
    auto w=setup();
    // This is the exact stationary rock from the failed Move in DirtyTools.log.
    assert(keys[2]==0x4014a84179b251b1ULL);
    const Pose resting=poses[2];
    auto q=orientation(resting);
    auto expected=slots[2].rock.savedRotation;
    assert(std::abs(std::abs(q.x*expected.x+q.y*expected.y+q.z*expected.z+q.w*expected.w)-1)<1e-6);
    int fragments=0;
    for (bool poisoned:{false,true}) {
        if (poisoned) {
            poses[2].axis[0][0]=std::numeric_limits<float>::quiet_NaN();
            poses[2].origin[1]=std::numeric_limits<double>::quiet_NaN();
            auto eye=resting.center();eye.y+=6;
            uint64_t recovered=0;
            assert(w.pick(eye,{0,-1,0},12,recovered) && recovered==keys[2]);
        }
        assert(!std::strcmp(w.act(keys[2],Move,{312,0,-380},fragments),"Moved the selected rock."));
        assert(poses[2].origin[0]==312 && poses[2].origin[2]==-380);
        for (int i=0;i<3;++i) for(int j=0;j<3;++j)
            assert(std::abs(poses[2].axis[i][j]-resting.axis[i][j])<1e-6);
    }
    slots.pop_back();refresh(); placed=synced=contacts=0;
    std::puts("Reported Valley rock: stationary Move, preserved rotation, inside-site destination and recovery from invalid physics passed.");
    Vec3 down{0,-1,0};Vec3 eye=poses[0].center();eye.y+=5;
    uint64_t selected=0;
    assert(w.pick(eye,down,10,selected) && selected==keys[0]);
    assert(w.pick(eye,down,1,selected) && !selected); // terrain occludes the rock
    Vec3 clear=eye;clear.x+=10;
    assert(w.pick(clear,down,20,selected)&&!selected);
    const Pose neighbor=poses[1];
    poses[1]=poses[0];poses[1].origin[1]+=2.5;
    assert(w.pick(eye,down,10,selected)&&selected==keys[1]); // nearest hit wins
    poses[1]=poses[0];
    int n=-1;
    w.act(keys[0],Break,{},n);
    assert(!crushed && slots.size()==2);
    poses[1]=neighbor;
    held=true;w.act(keys[0],Destroy,{},n);assert(slots.size()==2);held=false;
    w.act(keys[0],Move,{-224,0,3},n);assert(!placed);
    w.act(keys[0],Move,{5,0,6},n);
    assert(placed==1 && synced==1 && contacts==1 && poses[0].origin[0]==5 && poses[0].origin[2]==6);
    double minClearance=1000;
    for (int i=0;i<points[0].count;++i) {
        auto& v=points[0].point[i];auto d=poses[0].worldVector(v[0],v[1],v[2]);
        float h;game::GroundHeight(5+d.x,6+d.z,h);
        minClearance=std::min(minClearance,poses[0].origin[1]+d.y-h);
    }
    assert(std::abs(minClearance-.015)<1e-6 && std::memcmp(&poses[1],&neighbor,sizeof(Pose))==0);
    assert(w.pick(eye,down,10,selected)&&!selected);
    w.act(keys[0],Break,{},n);
    assert(crushed==1 && n==3 && slots.size()==1 && slots[0].rock.key==keys[1]);
    w.act(keys[0],Destroy,{},n);assert(slots.size()==1); // stale selection after compaction
    w.act(keys[1],Destroy,{},n);assert(slots.empty());
    std::puts("Valley rock pair: hull picking, nearest hit, terrain occlusion, held/overlapping protection, slope placement, fragment queue and stable-key destruction passed (native actions simulated).");
}
