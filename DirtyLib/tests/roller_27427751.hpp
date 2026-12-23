#pragma once
// Included by vehicle_instances.cpp with live-shaped twin vehicles and physics IDs.
namespace rollerTest {
using namespace dirtypacking;
static char frame[0x270]{},boxes[10*0xb0]{};
static uint32_t ids[10]{},slots[10]{},mask=0,cells[10][3]{};
static Vector<uint32_t> lists[10]{};
static dirtyterrain::Cell ground[64]{};
static std::vector<std::string> labels;
static int calls=0,failAt=0;
static float rate=0,moisture=0;
void contacts(const DirtyPackingCommand& command){
    auto site=siteMemory.data();
    vectorAt(site,roller274::boxesOffset,boxes,sizeof(boxes));
    writeAt(site,roller274::maskOffset,&mask);
    writeAt(frame,roller274::idsAt,&ids[0]);writeAt(frame,roller274::idLimitAt,ids+10);
    writeAt(frame,roller274::slotsAt,&slots[0]);writeAt(frame,roller274::slotLimitAt,slots+10);
    writeAt(frame,roller274::vectorsAt,&lists[0]);writeAt(frame,roller274::endAt,lists+10);
    DirtyDrumBox bar{1.253f,.099f,.0695f},skid{.0875f,.245f,1.263f};
    for(unsigned i=0;i<10;++i){
        ids[i]=0x800001;slots[i]=1;
        writeAt(boxes,0xb0*i+0x40,i<7?command.boxes[(i+1)/2]:i==7?bar:skid);
        cells[i][0]=1;
    }
    for(unsigned bits=0;bits<1024;++bits){
        for(unsigned i=0;i<10;++i){
            auto p=cells[i];lists[i]={p,p+((bits>>i)&1),p+3};
        }
        Pass pass{game::Session(),ids[0],{},command};
        const bool eligible=(bits&127)&&!(bits&896);
        assert(secondsFor(pass,uintptr_t(frame),1,100)==(eligible?.2f:0.f)&&!pass.failed);
        assert(!secondsFor(pass,uintptr_t(frame),1,100));
    }
    for(auto& list:lists)list={};
    auto p=cells[0];p[0]=0;p[1]=1;p[2]=1;
    lists[0]={p,p+3,p+3};
    auto rejects=[&]{
        Pass pass{game::Session(),0x800001,{},command};
        assert(!secondsFor(pass,uintptr_t(frame),0,100));
    };
    mask=1;rejects();mask=0;
    ids[0]=1;rejects();ids[0]=0x800001;
    slots[0]=2;rejects();slots[0]=1;
    lists[0].capacity=p+1;rejects();lists[0].capacity=p+3;
    Pass pass{game::Session(),ids[0],{},command};
    assert(!secondsFor(pass,uintptr_t(frame),0,0)&&!secondsFor(pass,uintptr_t(frame),0,NAN));
    assert(secondsFor(pass,uintptr_t(frame),0,1)==.2f&&pass.contacts.count==2);
    puts("PASS all 1024 drum, bar and skid combinations, stale IDs, masks, duplicate cells and load checks");
}
void exercise(char* body,char* live){
    auto panel=DirtyLib_GetVehiclePanelAPI(1);
    auto packing=DirtyLib_GetPackingAPI(1);
    assert(panel&&packing&&!DirtyLib_GetVehiclePanelAPI(2)&&!DirtyLib_GetPackingAPI(2));
    auto state=[](uint32_t id){
        DirtyCapability cap{sizeof(cap)};
        assert(DirtyLib_GetCapabilityAPI(1)->query(id,&cap));return cap.state;
    };
    assert(state(DIRTY_SERVICE_VEHICLE_PANEL)==DIRTY_CAP_REGISTER&&state(DIRTY_SERVICE_PACKING)==DIRTY_CAP_REGISTER);
    dirtypanel::provider=-1;
    assert(state(DIRTY_SERVICE_VEHICLE_PANEL)==DIRTY_CAP_CONFLICT&&state(DIRTY_SERVICE_PACKING)==DIRTY_CAP_REGISTER);
    dirtypanel::provider=1;provider=1;
    DirtyPackingCommand command{sizeof(command),1,"bin",4,
        {{1.2f,.74f,.12f},{1.2f,.70f,.12f},{1.2f,.57f,.10f},{1.2f,.37f,.08f}},.74f,.2f,.3f,1,0};
    // A uniform cross slope under a tilted drum needs no redistribution.
    DirtyVehiclePose tilted{{0,1,0},{.8,.6,0},{-.6,.8,0},{0,0,1}};
    Surface left{},right{};
    left.sample.elevation=.075;
    right.sample.elevation=.2625;
    left.sample.depth[0]=right.sample.depth[0]=.2f;
    right.x=1;
    assert(surface(left,tilted,command,0,0)&&surface(right,tilted,command,.25,0));
    exchangeDepth(left,right,1);
    assert(!left.delta&&!right.delta);
    assert(!surface(left,tilted,command,3,0)&&!surface(left,tilted,command,0,1));
    tilted.origin.y=2;
    assert(!surface(left,tilted,command,0,0));
    right.height+=.2;
    right.material=1;
    exchangeDepth(left,right,1);
    assert(!left.delta&&!right.delta);
    right.material=0;right.x=2;
    exchangeDepth(left,right,1);
    assert(!left.delta&&!right.delta);
    right.x=1;
    exchangeDepth(left,right,1);
    assert(left.delta>0&&left.delta<=.01&&right.delta==-left.delta);
    contacts(command);
    auto site=siteMemory.data();
    auto& build=game::fixture();
    const auto saved=build;
    build.materials=game::staging3::profile.materials;build.tally=game::staging3::profile.tally;
    build.terrain=game::staging3::profile.terrain;
    constexpr size_t stride=0x178;
    build.material_stride=stride;build.ground=game::staging3::profile.ground;
    char materials[4*stride]{};double ledger[]={1,2,3,4};
    const char* names[]={"sand","asphalt","ice","concrete"};
    for(unsigned i=0;i<4;++i){
        auto m=materials+i*stride;
        writeAt(m,0,names[i]);writeAt(m,8,strlen(names[i]));writeAt(m,0x20,names[i]);
        writeAt(m,0x40,uint8_t(i!=0));writeAt(m,0x12c,.8f);writeAt(m,0x130,1.f);
    }
    vectorAt(site,build.materials,materials,sizeof materials);vectorAt(site,build.tally,ledger,4);
    writeAt(site,roller274::wetPackOffset,.3f);
    char block[72]{};
    writeAt(site,roller274::blocksOffset,block);
    writeAt(site,build.ground+0x9c,8u);writeAt(site,build.ground+0xa0,8u);writeAt(site,build.ground+0xa4,1u);
    game::materialGrid=true;
    dirtyterrain::context.lastTick=-1;
    assert(state(DIRTY_SERVICE_PACKING)==DIRTY_CAP_READY);
    auto& grid=dirtyterrain::context.grid;
    grid.reader=+[](uintptr_t,uint32_t cell)->const dirtyterrain::Cell*{return ground+cell;};
    grid.writer=+[](uintptr_t,const int* index,const dirtyterrain::Cell* cell){
        if(++calls!=failAt)ground[index[0]]=*cell;
    };
    wetness=+[](uintptr_t,const dirtyterrain::Cell*){return moisture;};
    original=+[](uintptr_t){
        if(!active)return;
        rate=secondsFor(*active,uintptr_t(frame),0,500);
        assert(secondsFor(*active,uintptr_t(frame),1,500)==rate);
    };
    float axes[3][4]={{1},{0,1},{0,0,1}};
    memcpy(body+0x20,axes,sizeof axes);writeAt(body,0x60,DirtyVehicleVec{.25,1.04,.125});
    auto seat=dirtyvehicles::seat();
    assert(seat==dirtyvehicles::atSlot(0));
    assert(!packing->submit("Rig",dirtyvehicles::atSlot(1),&command));
    auto bad=command;bad.radius=NAN;assert(packing->submit("Rig",seat,&bad)==-1);
    bad=command;bad.bodyName[0]='x';assert(!packing->submit("Rig",seat,&bad));
    writeAt(live,0x80,1u);assert(!packing->submit("Rig",seat,&command));writeAt(live,0x80,0x800001u);
    auto run=[&](int id,float fraction=0.f){
        for(int i=0;i<2;++i){
            auto& cell=ground[i];cell={};
            cell.depth[0]=.1f;cell.material[0]=3;
            cell.depth[1]=i?.15f:.25f;cell.material[1]=uint8_t(id);
            writeAt(reinterpret_cast<char*>(cell.geometry),8,uint16_t(65535*fraction));
        }
        assert(packing->submit("Rig",seat,&command)==1);
        assert(packing->submit("Other",seat,&command)==-2);
        calls=0;bodies(game::Session());
        DirtyPackingStatus s{sizeof(s)};
        assert(packing->status(seat,&s)==1&&s.cells==2&&s.material==id&&rate==(command.vibrating?.2f:0.f));
        return s;
    };
    auto s=run(1);
    assert(s.state==DPACK_HARD_SURFACE&&s.percent==-1&&!calls);
    command.smoothAsphalt=1;
    block[0x30]=1;
    assert(run(1).state==DPACK_HARD_SURFACE&&!calls);
    block[0x30]=0;
    for(int id:{2,3})assert(run(id).state==DPACK_HARD_SURFACE&&!calls);
    command.vibrating=0;assert(run(1).state==DPACK_HARD_SURFACE&&!calls);
    assert(run(0,.8f).state==DPACK_NEEDS_VIBRATION);
    command.vibrating=1;moisture=1;
    assert(run(0,.2f).state==DPACK_TOO_WET);
    moisture=0;assert(run(0,.98f).state==DPACK_DONE);
    failAt=2;
    assert(run(1).leveling==DTERR_IO&&ground[0].depth[1]==.25f&&ground[1].depth[1]==.15f&&ledger[1]==2);
    failAt=0;
    s=run(1,.6f);
    assert(s.leveling==DTERR_OK&&s.movedM3>0&&ground[0].depth[1]<.25f&&ground[1].depth[1]>.15f);
    assert(double(ground[0].depth[1])+ground[1].depth[1]==double(.25f)+.15f&&ledger[1]==2);
    for(int i=0;i<2;++i){
        DirtyTerrainSample sample{};
        assert(dirtyterrain::describe(ground[i],sample)==DTERR_OK&&sample.depth[0]==.1f&&sample.material[0]==3&&
               sample.packing==uint16_t(.6f*65535));
    }
    auto savedList=lists[0];lists[0]={};
    bodies(game::Session());assert(packing->status(seat,&s)&&s.state==DPACK_NO_GROUND&&!s.cells);
    lists[0]=savedList;
    s=run(0,.5f);assert(s.state==DPACK_PACKING&&s.percent==50);
    puts("PASS packing states, vibration, exposed asphalt opt-in, hard exclusions, volume, lower layers and rollback");

    char context[0xd0]{};
    writeAt(context,8,game::Session());writeAt(context,0xc8,uintptr_t(123));
    dirtypanel::translate=+[](const char* text){return text;};
    dirtypanel::drawRow=+[](uintptr_t ctx,const char*,const char* label,bool,const char* value,uint16_t,const uintptr_t* tip){
        assert(ctx==123&&!tip[0]&&!tip[1]);labels.emplace_back(std::string(label)+"="+value);
    };
    DirtyVehiclePanelRow row{"RANGE","High",1};
    assert(panel->publish("Rig",seat,&row,1,1)==1);
    row.value[0]='X';
    assert(panel->publish("Second",seat,nullptr,0,1)==1);
    assert(panel->publish("Other",seat,&row,9,0)==-1);
    row.value[0]='\n';assert(panel->publish("Rig",seat,&row,1,0)==-1);
    for(int i=0;i<2;++i){
        labels.clear();dirtypanel::append(uintptr_t(context));
        assert(labels==std::vector<std::string>({"RANGE=High","VIBRATION=on","GROUND=sand 50%  packing"}));
    }
    assert(panel->publish("Rig",seat,nullptr,0,0)==1);
    labels.clear();dirtypanel::append(uintptr_t(context));assert(labels.size()==2);
    seatIndex=1;labels.clear();dirtypanel::append(uintptr_t(context));assert(labels.empty());
    seatIndex=0;
    assert(packing->clear("Other",seat)==-2);
    writeAt(site,32,123);
    dirtypanel::append(uintptr_t(context));assert(labels.empty()&&!packing->status(seat,&s));
    assert(packing->clear("Rig",seat)==1);
    game::materialGrid=false;build=saved;dirtyterrain::context.lastTick=-1;
    dirtypanel::provider=0;provider=0;
    puts("PASS native row arguments, copied text, owner isolation, both passes, seat change and expiry");
}
}
