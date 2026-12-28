#pragma once
// Exercise counted records on both supported builds.
namespace roadTest {
void exercise(){
    using namespace dirtyroad;
    auto api=DirtyLib_GetRoadAPI(1);
    assert(api&&api->size==sizeof(*api)&&api->version==1&&!DirtyLib_GetRoadAPI(2));
    auto state=[](uint32_t id){
        DirtyCapability cap{sizeof(cap)};
        assert(DirtyLib_GetCapabilityAPI(1)->query(id,&cap));return cap.state;
    };
    assert(state(DIRTY_SERVICE_ROAD_WHEELS)==DIRTY_CAP_REGISTER);
    assert(state(DIRTY_SERVICE_TIPPER_CRADLE)==DIRTY_CAP_REGISTER);
    assert(api->registerWheels("test",nullptr)==-1);
    assert(solo(game::Session()));
    siteMemory[9]=1;assert(!solo(game::Session()));siteMemory[9]=0;
    DirtyRoadSpec w{sizeof(w),{"rig","custom","base",6},{{2,"right"},{1,"left"}},25,5,1,
                    {3,1,-1,-3,0},{9,8,7,6,5,4,3,2,1,0}};
    assert(valid(w));
    auto bad=w;
    bad.nodes[8]=bad.nodes[0];assert(!valid(bad));
    bad=w;bad.pivots[1]=w.pivots[0];assert(!valid(bad));
    bad=w;bad.pivots[1].index=6;assert(!valid(bad));
    bad=w;bad.axleZ[4]=1;assert(!valid(bad));
    bad=w;bad.halfTrack=NAN;assert(!valid(bad));
    bad=w;bad.axleCount=6;assert(!valid(bad));
    bad=w;bad.size--;assert(api->registerWheels("test",&bad)==-1);
    auto ok=+[](){return true;};
    assert(wheels.add("a",&w,ok)==1&&api->registerWheels("a",&w)==1);
    bad=w;bad.steeringDegrees=26;assert(api->registerWheels("a",&bad)==-2);
    assert(state(DIRTY_SERVICE_ROAD_WHEELS)==DIRTY_CAP_READY);
    Registry<DirtyRoadSpec> refused;
    assert(refused.add("a",&w,[](){return false;})==-2&&refused.count==0);

    char def[0x2200]{},parts[6*site3::bodySpecStride]{};
    vectorAt(def,32,parts,sizeof(parts),site3::bodySpecStride);
    auto set=[&](int i,const char* name){
        writeAt(parts,i*site3::bodySpecStride,dirtygear::String{const_cast<char*>(name),strlen(name)});
    };
    set(0,"base");set(1,"left");set(2,"right");set(3,"lift");set(4,"outer");set(5,"rails");
    VehicleItem item{};
    item.id={w.target.vehicleClass,3};item.mod={w.target.modId,6};item.definition=uintptr_t(def);
    Vector<VehicleItem> list{&item,&item+1,&item+1};
    assert(identify(wheels,def,list));
    set(5,"wrong");assert(identify(wheels,def,list));
    set(2,"wrong");assert(!identify(wheels,def,list));set(2,"right");
    item.mod.length=3;assert(!identify(wheels,def,list));
    item.mod.length=6;w.target.vehicleClass[0]='x';assert(!identify(wheels,def,list));w.target.vehicleClass[0]='r';
    assert(!identify(wheels,parts,list));

    Wheel original[8]{},out[10]{};
    Binding rig[10]{};
    for(int i=0;i<8;i++)original[i]={i%2?1.f:-1.f,1,w.axleZ[i/2],0,11};
    for(int i=0;i<10;i++)rig[i]={9-i,i%8,1};
    Counted<Wheel> input{original,8,8};
    assert(!prepare(w,{original,8,7},{},out));
    char render[0x200]{};
    writeAt(def,layout::rig,render);
    vectorAt(render,layout::bindingOffset,rig,10);
    auto nodes=bindings(def);
    assert(nodes.begin==rig && nodes.end==rig+10);
    writeAt(render,layout::bindingOffset+16,size_t(9));
    assert(!bindings(def).begin);
    vectorAt(render,layout::bindingOffset,rig,10);
    rig[9].node=1;assert(!prepare(w,input,nodes,out)&&rig[8].wheel==0);
    rig[9].node=0;original[7].z=0;assert(!prepare(w,input,nodes,out));
    original[7].z=-3;assert(prepare(w,input,nodes,out)&&prepare(w,input,nodes,out));
    assert(original[0].lock==11&&out[0].lock==25&&!out[2].lock&&rig[8].wheel==8&&rig[9].wheel==9);
    assert(out[8].x==-1&&out[9].x==1&&!out[8].lock&&!out[9].lock&&!out[8].z&&!out[9].w);
    char live[6*site3::bodyStride]{},tires[(10*site3::contactStride)]{};
    for(int i=0;i<10;i++){
        writeAt(tires,i*site3::contactStride+16,out[i].x);writeAt(tires,i*site3::contactStride+24,out[i].z);
    }
    Vector<char> row{tires,tires+(10*site3::contactStride),tires+(10*site3::contactStride)};
    assert(compatible(w,row));
    char machine[0x2000]{};
    vectorAt(machine,site3::bodies,live,sizeof(live),site3::bodyStride);
    vectorAt(machine,site3::contacts,tires,sizeof(tires),site3::contactStride);
    assert(liveBodies(machine,w.target)==live);
    assert(compatible(w,records(machine,site3::contacts,site3::contactStride)));
    writeAt(machine,site3::bodies+16,size_t(5));
    assert(!liveBodies(machine,w.target));
    // Independent sides of a rear walking beam during a reverse turn.
    auto beam=w;
    beam.axleZ[2]=-2.949f;beam.axleZ[3]=-4.419f;
    auto mount=[&](int i,float y,float z){
        writeAt(tires,i*site3::contactStride+20,y);writeAt(tires,i*site3::contactStride+24,z);
    };
    mount(4,.868237f,-2.952088f);mount(6,.733628f,-4.415912f);
    mount(5,.903225f,-2.956153f);mount(7,.698640f,-4.411847f);
    assert(compatible(beam,row));
    auto four=beam;four.axleCount=4;
    assert(compatible(four,{tires,tires+(8*site3::contactStride),tires+(10*site3::contactStride)}));
    mount(7,.698640f,-4.399f);assert(!compatible(beam,row));
    mount(7,.903225f,-4.411847f);assert(!compatible(beam,row));
    mount(7,NAN,-4.411847f);assert(!compatible(beam,row));
    mount(7,.698640f,-4.411847f);
    writeAt(tires,5*site3::contactStride+16,-1.f);assert(!compatible(beam,row));
    writeAt(tires,5*site3::contactStride+16,1.f);
    mount(9,1,.004f);assert(!compatible(beam,row));
    for(int i=4;i<10;i++)mount(i,1,out[i].z);
    assert(compatible(w,row));
    row.end-=(2*site3::contactStride);assert(!compatible(w,row));
    bad=w;bad.axleCount=4;assert(valid(bad)&&prepare(bad,input,{},out)&&compatible(bad,row));
    writeAt(tires,16,0.f);assert(!compatible(bad,row));
    // Frame points along +X. Both pivot angles must use that frame.
    writeAt(live,40,-1.f);writeAt(live,64,1.f);
    for(int i=1;i<=2;i++){
        writeAt(live,i*site3::bodyStride+64,.8f);writeAt(live,i*site3::bodyStride+72,i==1?.6f:-.6f);
    }
    steer(w,live,tires);
    assert(field<float>(tires,layout::steering)==25*radians&&field<float>(tires,site3::contactStride+layout::steering)==-25*radians);
    for(int i=2;i<10;i++)assert(!field<float>(tires,i*site3::contactStride+layout::steering));

    puts("PASS road registration, 4/5 axles, wheel geometry, walking beams and relative yaw");
}
}
namespace panelTest {
std::vector<std::string> labels;
void exercise(){
    auto api=DirtyLib_GetVehiclePanelAPI(1);
    assert(api && api->size==sizeof(*api) && !DirtyLib_GetVehiclePanelAPI(2));
    auto vehicle=dirtyvehicles::seat();
    assert(vehicle);
    char panel[0xe0]{};
    writeAt(panel,8,game::Session());
    writeAt(panel,dirtypanel::layout::contextOffset,uintptr_t(123));
    dirtypanel::drawRow=+[](uintptr_t ctx,const char*,const char* label,bool,const char* value,dirtypanel::Flags flags,const uintptr_t* tip){
        assert(ctx==123 && !tip[0] && !tip[1] && flags==(site3::dec26?0xffffffff00000000ULL:0));
        labels.emplace_back(std::string(label)+"="+value);
    };
    DirtyVehiclePanelRow row{"RANGE","High",1};
    auto draw=[&](){labels.clear();dirtypanel::append(uintptr_t(panel));return labels.size();};
    assert(api->publish("Rig",vehicle,&row,1,1)==-1);
    assert(api->publish("Rig",vehicle,nullptr,1,0)==-1);
    dirtypanel::provider=1;
    assert(api->publish("Rig",vehicle,&row,1,0)==1);
    row.value[0]='L';
    assert(draw()==1 && labels[0]=="RANGE=High");
    assert(api->publish("Other",vehicle,&row,1,0)==1 && draw()==2);
    assert(api->publish("Other",vehicle,nullptr,0,0)==1 && draw()==1);
    dirtypanel::pages[0].tick-=2;
    assert(!draw());
    assert(api->publish("Rig",vehicle,&row,1,0)==1 && draw()==1);
    assert(api->publish("Rig",vehicle,nullptr,0,0)==1 && !draw());
    dirtypanel::provider=0;
    puts("PASS seated vehicle panel, copied rows, multiple owners, clearing and expiry");
}
}
