#include "../src/station.cpp"
#include <cassert>
int lastValue=-1;
void noop(int value) {lastValue=value;}
void fixtureInsert(bool left,ShipNode* node,ShipNode* parent,ShipNode*) {
    if(left) parent->left=node;
    else parent->right=node;
}
bool nativeLever(const char*,const LeverName* name,double* value,bool* toggle) {
    auto key=std::string_view(name->data,name->length);
    if(key=="missing") return false;
    *toggle=key=="press";
    *value=0.25;
    return true;
}
int main() {
    auto api=DirtyLib_GetAPI(1);
    assert(api && !DirtyLib_GetAPI(2) && api->size==sizeof(*api));
    auto runtime=DirtyLib_GetRuntimeAPI(1);
    assert(runtime && runtime->size==sizeof(*runtime) && runtime->version==1 && !DirtyLib_GetRuntimeAPI(2));
    DirtyRuntimeStatus runtimeStatus{sizeof(runtimeStatus)};
    runtimeadapter::initialize();
    assert(runtime->status(&runtimeStatus) && runtimeStatus.state==DIRTY_RUNTIME_UNSUPPORTED && !runtimeStatus.active);
    assert(!exactExecutable());
    assert(api->offer("Demo","custom_rig","First",150,1));
    assert(api->offer("Demo","custom_rig","First",150,1));
    assert(!api->offer("Rival","custom_rig","Second",300,1));
    assert(DirtyLib_RegisterTrailerOfferV1("Demo","test_trailer","Tow",50));
    assert(DirtyLib_RegisterTrailerOfferV1("Demo","test_trailer","Tow",50));
    assert(!api->offer("Demo","test_trailer","Tow",50,1));
    assert(!DirtyLib_RegisterTrailerOfferV1("Rival","test_trailer","Tow",50));
    assert(!api->price("Rival","custom_rig",0));
    assert(api->price("Demo","custom_rig",200));
    assert(api->offer("Demo","custom_rig","First",150,1));
    assert(!api->offer("Demo","custom_rig","First",200,1));
    assert(listings.at("custom_rig").price==200);
    assert(!api->price("Demo","custom_rig",NAN));
    assert(api->axis("Demo","custom_rig","speed_axis",0.5));
    assert(!api->axis("Rival","custom_rig","speed_axis",0));
    assert(!api->axis("Demo","custom_rig","speed_axis",2));
    assert(api->menu("Demo","Gears","Show gears",1,noop));
    assert(!api->menu("Demo","Gears","Different",1,noop));
    assert(api->menu("Second","Gears","Different",1,noop));
    assert(!api->saveSetting("x]\n","bad",1));
    assert(api->gradePanel(1)==0);
    // Exercise the actual vehicle/control lookup against separate synthetic site and definition storage.
    std::vector<char> site(0x16000),machine(0xf00),host(32);
    const char* machines[]={machine.data()};
    GameString type{}; copy(type,"custom_rig",10);
    GameString* types[]={&type};
    *reinterpret_cast<Vector<const char*>*>(site.data()+0x15750)={machines,machines+1,machines+1};
    *reinterpret_cast<Vector<GameString*>*>(site.data()+0x15768)={types,types+1,types+1};
    *reinterpret_cast<char**>(host.data()+0x10)=site.data()+0x49e0;
    float result=0;
    assert(customAxis(host.data(),machine.data(),"speed_axis",&result) && result==0.5f);
    assert(!customAxis(host.data(),machine.data(),"other_axis",&result));
    assert(!customAxis(host.data(),host.data(),"speed_axis",&result));
    *reinterpret_cast<const char**>(host.data()+8)=machine.data();
    originalControl=nativeLever;
    auto readLever=[&](const char* key,double& value,bool& toggle){
        LeverName name{strlen(key),key};
        return dt10ControlValue(host.data(),&name,&value,&toggle);
    };
    double lever=0;
    bool toggle=false;
    assert(readLever("speed_axis",lever,toggle) && lever==0.5 && !toggle);
    assert(readLever("other_axis",lever,toggle) && lever==0.25 && !toggle);
    assert(readLever("press",lever,toggle) && lever==0.25 && toggle);
    assert(!readLever("missing",lever,toggle));
    allocate=malloc; release=free;
    ShipNode header{}, seed{};
    copy(seed.key,"dozer",5); header.parent=&seed; size_t shipments=1;
    assert(mergeDelivery(&header,&shipments,"dozer_dt10",fixtureInsert) && shipments==2);
    assert(seed.right && matches(seed.right->key,"dozer_dt10") && matches(*seed.right->delivery.begin,"dozer_dt10"));
    assert(mergeDelivery(&header,&shipments,"dozer_dt10",fixtureInsert) && shipments==2);
    assert(!mergeDelivery(&header,&shipments,"dozer",fixtureInsert) && shipments==2);
    release(seed.right->delivery.begin); release(seed.right);
    Vector<Offer> table{};
    Listing stock{"fixture","dozer","stock",120000,false};
    Listing custom{"fixture","dozer_dt10","DT10 with distinct delivery",980000,true};
    assert(mergeOffer(&table,stock,false));
    auto previous=table;
    assert(mergeOffer(&table,custom,false));
    assert(table.end-table.begin==2 && matches(table.begin[0].id,"dozer") && matches(table.begin[1].id,"dozer_dt10"));
    auto rows=table.begin;
    custom.price=25; custom.explicitPrice=true;
    assert(mergeOffer(&table,custom,false) && rows==table.begin && rows[1].price==25);
    assert(mergeOffer(&table,custom,true) && rows[1].price==0 && rows[0].price==120000);
    for(auto view:{previous,table}) {
        for(auto r=view.begin;r!=view.end;++r) {clear(r->id);clear(r->tagline);}
        release(view.begin);
    }
    VehicleItem imported[6]{};
    const char* ids[]={"fresh","no_definition","duplicate","duplicate","stock","no_board"};
    for(size_t i=0;i<6;++i) {
        assert(copy(imported[i].id,ids[i],strlen(ids[i])));
        imported[i].definition=i==1 ? 0 : 1;
    }
    BoardRow board[]={{"fresh",nullptr,nullptr,0x100,0}, {"no_definition",nullptr,nullptr,0x100,0},
                      {"duplicate",nullptr,nullptr,0x100,0}, {"stock",nullptr,nullptr,0x100,0},
                      {"stock",nullptr,nullptr,0,0}};
    assert(discoverProfileVehicles({board,5},{imported,imported+6,imported+6})==std::vector<std::string>{"fresh"});
    assert(saveSetting("Demo","Gears",0));
    auto actions=DirtyLib_GetActionAPI(1);
    assert(actions && actions->version==1 && actions->size==sizeof(*actions) && !DirtyLib_GetActionAPI(2));
    assert(api->menu("Demo","Pulse","Pulse",-1,noop));
    int found=0;
    actions->visit([](void* context,const char* owner,const char* key,const char* label,int state) {
        if(strcmp(owner,"Demo")) return;
        if(!strcmp(key,"Gears")) {
            assert(!strcmp(label,"Show gears") && state==0);
            assert(DirtyLib_GetActionAPI(1)->queue(owner,key)); // visitor may re-enter the registry
            ++*static_cast<int*>(context);
        } else if(!strcmp(key,"Pulse")) {
            assert(state==-1);
            ++*static_cast<int*>(context);
        }
    },&found);
    assert(found==2 && !actions->queue("Missing","Gears") && !actions->queue(nullptr,"Pulse"));
    assert(setting("Demo","Gears",1)==0);
    modactions::dispatch();
    assert(lastValue==1 && setting("Demo","Gears",0)==1);
    assert(actions->queue("Demo","Gears"));
    modactions::dispatch();
    assert(lastValue==0 && setting("Demo","Gears",1)==0);
    assert(actions->queue("Demo","Pulse"));
    modactions::dispatch();
    assert(lastValue==1 && setting("Demo","Pulse",-1)==-1);
    puts("Passed action callbacks and persistence, unique profile vehicle discovery, native catalogue layout, independent listings, repeated price changes and free precedence.");
    puts("Passed ABI, unknown EXE, ownership, price validation, axes, menu IDs and inactive grade.");
}

