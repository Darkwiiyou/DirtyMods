// Use the real registration and draw dispatcher with a local table and renderer.
#pragma once
#include <thread>

namespace poseTest {
using namespace dt10tracks;
template<class T> T& at(char* p,size_t offset){return *reinterpret_cast<T*>(p+offset);}
alignas(32) char trucks[2][0x1940]{},resource[64]{},nodes[3*80]{};
Primitive primitives[4]{{1},{1},{0},{9}};
Pose hubs[2]{};
Draw rows[8]{};
int calls=0,draws=0;
bool invalid=false;

uintptr_t render(const char*,Vector<Draw>* list,bool alternate){
    ++draws;
    Vector<Draw> before{};
    assert(decodeRows(list,1,before) && before.end-before.begin==1);
    // Retain a prior machine's record even when the vector moves.
    std::fill_n(rows,8,*list->begin);
    rows[2].primitive=1;
    rows[3].primitive=2;
    rows[4].primitive=3;
    rows[5].primitive=4;
    rows[6].mesh=18;
    rows[7].category=2;
    encodeRows(list,Vector<Draw>{rows,rows+8,rows+8});
    return alternate?99:42;
}
void callback(DirtyModelNode* model,int count,const DirtyModelPose* wheels,int wheelCount){
    auto owner=DirtyLib_ModelPoseOwner();
    assert(owner && count==3 && model[0].drawn && model[1].drawn && !model[2].drawn);
    assert(model[1].pose.position[1]==5 && !model[1].changed);
    if (++calls==1){
        assert(owner==uintptr_t(trucks[0]));
        std::thread other([]{assert(!DirtyLib_ModelPoseOwner());});
        other.join();
        Draw nested[]={rows[1],rows[3]};
        Vector<Draw> list{nested,nested+2,nested+2};
        poseModels(trucks[1],list,0);
        assert(DirtyLib_ModelPoseOwner()==owner && nested[0].pose.position[1]==5);
    }
    int id=owner==uintptr_t(trucks[0])?0:1;
    assert(owner==uintptr_t(trucks[id]));
    assert(wheelCount==1 && wheels && wheels->position[0]==10+id);
    model[0].pose.position[1]=99; // No changed flag.
    model[1].pose.axes[0][0]=2;
    model[1].pose.axes[0][3]=22;
    model[1].pose.axes[3][2]=33;
    model[1].pose.position[3]=44;
    model[1].pose.position[1]=invalid?NAN:7;
    model[1].changed=!id;
    model[2].changed=1;
}
void exercise(){
    assert(!nativeReady && !dirtyvehicles::staging && stationLayout==&stationStaging3);
    auto state=[]{
        DirtyCapability c{sizeof(c)};
        assert(DirtyLib_GetCapabilityAPI(1)->query(DIRTY_SERVICE_MODEL_POSE,&c));
        return c.state;
    };
    auto reg=[] {return DirtyLib_RegisterModelPose(1,3,4,1,"bed",callback);};
    assert(!reg() && state()==DIRTY_CAP_UNSUPPORTED);
    dirtyvehicles::staging=true;
    game::staging3::siteEnabled=true;
    assert(!reg() && state()==DIRTY_CAP_UNSUPPORTED);
    site3::poseEnabled=true;
    assert(state()==DIRTY_CAP_REGISTER);
    std::vector<unsigned char> memory(game::staging3::imageSize);
    image=uintptr_t(memory.data());
    auto& slot=*reinterpret_cast<NativeDraw*>(image+site3::drawSlot);
    slot=render;
    assert(!DirtyLib_RegisterModelPose(2,3,4,1,"bed",callback));
    assert(!DirtyLib_RegisterModelPose(1,513,4,1,"bed",callback));
    assert(!DirtyLib_RegisterModelPose(1,3,65537,1,"bed",callback));
    assert(!DirtyLib_RegisterModelPose(1,3,4,3,"bed",callback));
    assert(!DirtyLib_RegisterModelPose(1,3,4,1,"bed",nullptr));
    assert(state()==DIRTY_CAP_REGISTER && !reg() && slot==render);
    assert(!observerCount && state()==DIRTY_CAP_CONFLICT);
    dirtyvehicles::poseProvider=0;
    slot=reinterpret_cast<NativeDraw>(image+site3::draw);
    assert(reg() && reg() && slot==collect && state()==DIRTY_CAP_READY);
    assert(!DirtyLib_RegisterModelPose(1,3,4,1,"bed",[](DirtyModelNode*,int,const DirtyModelPose*,int){}));
    assert(observerCount==1 && !DirtyLib_ModelPoseOwner());
    original=render;
    char label[]="bed";
    auto& name=at<GameString>(nodes,80);
    name.data=label;name.length=3;
    at<Vector<char>>(resource,0)={nodes,nodes+sizeof(nodes),nodes+sizeof(nodes)};
    if(stationStaging3.counted){
        Counted<char> n{nodes,3,3};
        memcpy(resource,&n,sizeof n);
    }
    auto& parts=at<Vector<Primitive>>(resource,0x18);
    encodeRows(&parts,Vector<Primitive>{primitives,primitives+4,primitives+4});
    for(int i=0;i<2;++i){
        auto p=trucks[i];
        hubs[i].position[0]=10+i;
        encodeRows(p+0xf8,Vector<Pose>{hubs+i,hubs+i+1,hubs+i+1});
        at<const char*>(p,stationStaging3.counted?0x5b8:0x588)=resource;
        at<int>(p,site3::meshId)=17;
        at<int>(p,0x102c)=-1;
    }
    Draw prior{};
    prior.mesh=17;prior.category=3;prior.pose.position[1]=5;
    prior.pose.axes[3][2]=NAN;prior.pose.axes[3][1]=NAN;
    auto pass=[&](int id,bool change,bool alternate=false){
        Vector<Draw> list{&prior,&prior+1,&prior+1};
        encodeRows(&list,list);
        assert(slot(trucks[id],&list,alternate)==(alternate?99:42));
        assert(!DirtyLib_ModelPoseOwner() && list.begin==rows && prior.pose.position[1]==5);
        for(int i=0;i<8;++i){
            const bool changed=change && (i==1 || i==2);
            const auto& p=rows[i].pose;
            assert(p.position[1]==(changed?7:5) && p.axes[0][0]==(changed?2:0));
            assert(std::isnan(p.axes[3][2]) && p.axes[0][3]==0 && p.position[3]==0);
        }
    };
    pass(0,true);pass(1,false);pass(0,true);
    invalid=true;pass(0,false);invalid=false;
    assert(calls==5);
    pass(0,false,true);
    label[0]='x';pass(0,false);label[0]='b';
    --parts.end;pass(0,false);++parts.end;
    --parts.capacity;pass(0,false);++parts.capacity;
    at<int>(trucks[0],site3::meshId)=23;pass(0,false);
    assert(calls==5 && draws==9 && hubs[0].position[0]==10 && hubs[1].position[0]==11);
    observerCount=0;original=nullptr;dirtyvehicles::poseProvider=0;
    site3::poseEnabled=false;game::staging3::siteEnabled=false;dirtyvehicles::staging=false;image=0;
    puts("PASS model registration, conflict, moved draw list, twin owners, nested and thread scope, pose and wheel copies");
}
}
