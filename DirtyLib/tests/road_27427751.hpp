#pragma once
// Called from the vehicle fixture with build 27427751 selected.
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
    assert(api->registerCradle("test",nullptr)==-1);
    assert(solo(game::Session()));
    siteMemory[9]=1;assert(!solo(game::Session()));siteMemory[9]=0;
    DirtyRoadSpec w{sizeof(w),{"rig","custom","base",6},{{2,"right"},{1,"left"}},25,5,1,
                    {3,1,-1,-3,0},{9,8,7,6,5,4,3,2,1,0}};
    DirtyTipperSpec c{sizeof(c),w.target,{5,"rails"},{3,"lift"},{4,"outer"},{0,2,-3},{.07f,.01f,.1f},.2f,2};
    assert(valid(w)&&valid(c));
    auto bad=w;
    bad.nodes[8]=bad.nodes[0];assert(!valid(bad));
    bad=w;bad.pivots[1]=w.pivots[0];assert(!valid(bad));
    bad=w;bad.pivots[1].index=6;assert(!valid(bad));
    bad=w;bad.axleZ[4]=1;assert(!valid(bad));
    bad=w;bad.halfTrack=NAN;assert(!valid(bad));
    bad=w;bad.axleCount=6;assert(!valid(bad));
    bad=w;bad.size--;assert(api->registerWheels("test",&bad)==-1);
    auto invalid=c;invalid.cradle=c.arm;assert(!valid(invalid));
    invalid=c;invalid.tolerance[2]=NAN;assert(!valid(invalid));
    invalid=c;invalid.foldedDegrees=0;assert(!valid(invalid));
    auto ok=+[](){return true;};
    assert(cradles.add("a",&c,ok)==1&&api->registerCradle("a",&c)==1);
    assert(api->registerCradle("b",&c)==-2);
    invalid=c;invalid.seat[0]=.1f;assert(api->registerCradle("a",&invalid)==-2);
    assert(state(DIRTY_SERVICE_ROAD_WHEELS)==DIRTY_CAP_REGISTER);
    assert(wheels.add("a",&w,ok)==1&&api->registerWheels("a",&w)==1);
    bad=w;bad.steeringDegrees=26;assert(api->registerWheels("a",&bad)==-2);
    assert(state(DIRTY_SERVICE_ROAD_WHEELS)==DIRTY_CAP_READY&&state(DIRTY_SERVICE_TIPPER_CRADLE)==DIRTY_CAP_READY);
    Registry<DirtyTipperSpec> refused;
    assert(refused.add("a",&c,[](){return false;})==-2&&refused.count==0);

    char def[128]{},parts[6*site3::bodySpecStride]{};
    vectorAt(def,32,parts,sizeof(parts));
    auto set=[&](int i,const char* name){
        writeAt(parts,i*site3::bodySpecStride,dirtygear::String{const_cast<char*>(name),strlen(name)});
    };
    set(0,"base");set(1,"left");set(2,"right");set(3,"lift");set(4,"outer");set(5,"rails");
    VehicleItem item{};
    item.id={w.target.vehicleClass,3};item.mod={w.target.modId,6};item.definition=uintptr_t(def);
    Vector<VehicleItem> list{&item,&item+1,&item+1};
    assert(identify(wheels,def,list)&&identify(cradles,def,list));
    set(5,"wrong");assert(identify(wheels,def,list)&&!identify(cradles,def,list));
    set(2,"wrong");assert(!identify(wheels,def,list));set(2,"right");
    item.mod.length=3;assert(!identify(wheels,def,list));
    item.mod.length=6;w.target.vehicleClass[0]='x';assert(!identify(wheels,def,list));w.target.vehicleClass[0]='r';
    assert(!identify(wheels,parts,list));

    Wheel original[8]{},out[10]{};
    Binding rig[10]{};
    for(int i=0;i<8;i++)original[i]={i%2?1.f:-1.f,1,w.axleZ[i/2],0,11};
    for(int i=0;i<10;i++)rig[i]={9-i,i%8,1};
    Span<Wheel> input{original,original+8,original+8};
    Vector<Binding> nodes{rig,rig+10,rig+10};
    rig[9].node=1;assert(!prepare(w,input,nodes,out)&&rig[8].wheel==0);
    rig[9].node=0;original[7].z=0;assert(!prepare(w,input,nodes,out));
    original[7].z=-3;assert(prepare(w,input,nodes,out)&&prepare(w,input,nodes,out));
    assert(original[0].lock==11&&out[0].lock==25&&!out[2].lock&&rig[8].wheel==8&&rig[9].wheel==9);
    assert(out[8].x==-1&&out[9].x==1&&!out[8].lock&&!out[9].lock&&!out[8].z&&!out[9].w);
    char live[6*site3::bodyStride]{},tires[4160]{};
    for(int i=0;i<10;i++){
        writeAt(tires,i*416+16,out[i].x);writeAt(tires,i*416+24,out[i].z);
    }
    Vector<char> row{tires,tires+4160,tires+4160};
    assert(compatible(w,row));
    // Independent sides of a rear walking beam during a reverse turn.
    auto beam=w;
    beam.axleZ[2]=-2.949f;beam.axleZ[3]=-4.419f;
    auto mount=[&](int i,float y,float z){
        writeAt(tires,i*416+20,y);writeAt(tires,i*416+24,z);
    };
    mount(4,.868237f,-2.952088f);mount(6,.733628f,-4.415912f);
    mount(5,.903225f,-2.956153f);mount(7,.698640f,-4.411847f);
    assert(compatible(beam,row));
    auto four=beam;four.axleCount=4;
    assert(compatible(four,{tires,tires+3328,tires+4160}));
    mount(7,.698640f,-4.399f);assert(!compatible(beam,row));
    mount(7,.903225f,-4.411847f);assert(!compatible(beam,row));
    mount(7,NAN,-4.411847f);assert(!compatible(beam,row));
    mount(7,.698640f,-4.411847f);
    writeAt(tires,5*416+16,-1.f);assert(!compatible(beam,row));
    writeAt(tires,5*416+16,1.f);
    mount(9,1,.004f);assert(!compatible(beam,row));
    for(int i=4;i<10;i++)mount(i,1,out[i].z);
    assert(compatible(w,row));
    row.end-=832;assert(!compatible(w,row));
    bad=w;bad.axleCount=4;assert(valid(bad)&&prepare(bad,input,{},out)&&compatible(bad,row));
    writeAt(tires,16,0.f);assert(!compatible(bad,row));
    // Frame points along +X. Both pivot angles must use that frame.
    writeAt(live,40,-1.f);writeAt(live,64,1.f);
    for(int i=1;i<=2;i++){
        writeAt(live,i*224+64,.8f);writeAt(live,i*224+72,i==1?.6f:-.6f);
    }
    steer(w,live,tires);
    assert(field<float>(tires,0xb4)==25*radians&&field<float>(tires,416+0xb4)==-25*radians);
    for(int i=2;i<10;i++)assert(!field<float>(tires,i*416+0xb4));

    cradle::Pose deck{},seat{};
    deck.axis[0][2]=-1;deck.axis[1][1]=1;deck.axis[2][0]=1;deck.p[2]=45;
    for(int i=0;i<3;i++){seat.axis[i][i]=1;seat.p[i]=c.seat[i];}
    auto bin=cradle::compose(deck,seat);
    assert(bin.p[0]==-3&&bin.p[1]==2&&bin.p[2]==45);
    assert(cradle::seated(c,cradle::relative(deck,bin))&&cradle::folded(c,deck,deck,deck));
    bin.p[1]+=.02;assert(!cradle::seated(c,cradle::relative(deck,bin)));
    bin=deck;bin.axis[2][0]=.999f;assert(!cradle::folded(c,deck,deck,bin));
    puts("PASS road registration, 4/5 axles, wheel geometry, relative yaw and Tipper seating");
}
}
