// The image check reads bytes only. The station checks call local fixtures.
namespace stationTest {
void checkImage(uintptr_t base) {
    assert(station3::matchesLayout(base));
    allocate=malloc;
    release=free;
    assert(dirtycore::failure && !station3::select(base));
    dirtycore::failure=nullptr;
    allocate=nullptr;
    assert(!station3::select(base));
    allocate=malloc;
    assert(station3::select(base) && stationLayout==&station97682 && image==base);
    stationLayout=nullptr;
    image=0;
    dirtycore::failure="Build selection in progress";

    // Change one byte at a time in a non-executable copy of the relevant regions.
    std::vector<unsigned char> data(game::staging3::imageSize);
    const uintptr_t checks[] = {station97682.catalogue,station97682.shipments,station97682.insert,
        station97682.items,station97682.board,0x543aea,0x543b2c,0x543c5c,0x543c66,0x543c90,
        0x54404c,0x544083,0xe7400,0x139863c,0x13dd26a,0x13da708,0x13da762,0x13daa0c,0x13daa1c};
    memcpy(data.data(),reinterpret_cast<const void*>(base),4096);
    for(auto at:checks) memcpy(data.data()+at,reinterpret_cast<const void*>(base+at),16);
    auto copyBase=reinterpret_cast<uintptr_t>(data.data());
    assert(station3::matchesLayout(copyBase));
    for(auto at:checks) {
        data[at]^=1;
        assert(!station3::matchesLayout(copyBase));
        data[at]^=1;
    }
    puts("PASS station entries and layout, rejected changed code and missing allocator");
}

constexpr size_t first=station3::stockRows;
unsigned char ready=0;
BoardRow rows[first+6]{};
BoardSpan current{rows,first+5};
VehicleItem imported[6]{};
struct Registry { char pad[0x30]; Vector<VehicleItem> items; } registry{};
Vector<Offer> catalogue{};
struct Shipments { char pad[32]; ShipNode header; } ships{};
ShipNode seed{};
size_t& count() {return *reinterpret_cast<size_t*>(reinterpret_cast<char*>(&ships)+64);}
int reads=0;
BoardSpan* board(BoardSpan* out) { ++reads; *out=current; return out; }
char* items() {return reinterpret_cast<char*>(&registry);}
char* deliveries() {return reinterpret_cast<char*>(&ships);}
Vector<Offer>* offers() {return &catalogue;}
void insert(bool left,ShipNode* node,ShipNode* parent,ShipNode* header) {
    assert(header==&ships.header);
    (left ? parent->left : parent->right)=node;
}
void resetShipments() {
    seed={};
    assert(copy(seed.key,"dozer",5));
    ships.header.parent=&seed;
    count()=1;
}
void fleet(const DirtyApi* api) {
    // Exercise the station API alone. No native machine factories or client DLLs.
    constexpr const char* ids[] = {"dozer_dt10","k1m_dozer","k1m_hauler","hooklift_paving","xl_loader_r2",
        "compactor_wp12","compactor_wp20","compactor_wp25","compactor_wg20","mj_dl50","mj_da45s",
        "lvsr_road_r2","mjlb150","mjsd50","mjpt14"};
    constexpr size_t n=std::size(ids);
    BoardRow boardRows[first+n]{};
    VehicleItem definitions[n]{};
    current={boardRows,first+n};
    registry.items={definitions,definitions+n,definitions+n};
    listings.clear();
    catalogue={};
    resetShipments();
    for (size_t i=0;i<n;++i) {
        boardRows[first+i]={ids[i],nullptr,nullptr,0x100};
        auto& item=definitions[i];
        assert(copy(item.id,ids[i],strlen(ids[i])) && copy(item.mod,"fleet",5));
        item.definition=i+1;
        if (i>=12) assert(DirtyLib_RegisterTrailerOfferV1("Test",ids[i],"Trailer",100+i));
        else assert(api->offer("Test",ids[i],"Fleet vehicle description",100+i,1));
    }
    for (int pass=0;pass<3;++pass) {
        if (pass==1) resetShipments();
        if (pass==2) catalogue={};
        service();
        assert(catalogue.end-catalogue.begin==n && count()==1+n);
        for (size_t i=0;i<n;++i) {
            assert(api->offerState("Test",ids[i])==2);
            auto row=findOffer(catalogue,ids[i]);
            assert(row && row->price==100+i && boardRows[first+i].flags==(i>=12 ? 0x102 : 0x100));
            auto node=ships.header.parent;
            while (node && !matches(node->key,ids[i]))
                node=strcmp(ids[i],node->key.data)<0 ? node->left : node->right;
            assert(node && node->delivery.end==node->delivery.begin+1 && matches(*node->delivery.begin,ids[i]));
        }
    }
    current={};
    registry.items={};
    puts("PASS 15 simulated fleet rows, matching shipments, independent table replacements");
}
void exercise(const DirtyApi* api) {
    allocate=malloc;
    release=free;
    StationLayout fixture{0,0,(uintptr_t)offers,(uintptr_t)deliveries,(uintptr_t)board,
        (uintptr_t)insert,(uintptr_t)items,(uintptr_t)&ready,0x30,27397682};
    stationLayout=&fixture;
    image=0;
    resetShipments();
    rows[0]={"dozer",nullptr,nullptr,0x100};
    rows[1]={"large_bucket",nullptr,nullptr,0x101};
    const char* ids[]={"rover","test_trailer","test_bucket","wheel_loader","test_scoop"};
    for(size_t i=0;i<5;++i) {
        rows[first+i]={ids[i],nullptr,nullptr,0x100};
        assert(copy(imported[i].id,ids[i],strlen(ids[i])));
        assert(copy(imported[i].mod,"pack",4));
        imported[i].definition=i+1;
    }
    rows[first+1].flags=0xabcd0100;
    rows[first+2].flags=rows[first+4].flags=0x101;
    registry.items={imported,imported+5,imported+6};
    Listing stock{"Stock","dozer","Stock",120000,false};
    assert(mergeOffer(&catalogue,stock,false));
    auto offer=[](const char* id){return findOffer(catalogue,id);};
    auto state=[&](const char* id){return api->offerState("Test",id);};
    assert(api->offer("Test","rover","Test",10,1) && state("rover")==1);
    assert(!api->offer("Other","rover","Test",10,1));
    assert(!api->offer("Test","rover","Changed",10,1));
    assert(!api->price("Other","rover",5));
    service();
    assert(!reads && count()==1 && !offer("rover"));
    ready=1;
    imported[0].definition=0;
    service();
    assert(reads && !offer("rover") && !offer("wheel_loader"));
    imported[0].definition=1;
    rows[first+5]=rows[first];
    ++current.count;
    service();
    assert(!offer("rover") && state("rover")==1);
    --current.count;
    imported[5]=imported[0];
    ++registry.items.end;
    service();
    assert(!offer("rover") && count()==1);
    --registry.items.end;
    allocate=+[](size_t)->void* {return nullptr;};
    service();
    assert(!offer("rover") && count()==1);
    allocate=malloc;
    service();
    assert(state("rover")==2 && count()==2 && offer("rover")->price==10);
    auto shipment=seed.right;
    assert(shipment && matches(shipment->key,"rover") && matches(*shipment->delivery.begin,"rover"));
    assert(api->offer("Test","dozer","Stock request",12,0));
    assert(api->price("Test","rover",42));
    service();
    assert(offer("rover")->price==42 && offer("dozer")->price==120000 && count()==2);
    assert(api->price("Test","dozer",23));
    assert(DirtyLib_RegisterTrailerOfferV1("Test","test_trailer","Trailer",50));
    assert(!DirtyLib_RegisterTrailerOfferV1("Other","test_trailer","Trailer",50));
    assert(!api->offer("Test","test_trailer","Trailer",50,1));
    assert(DirtyLib_RegisterTrailerOfferV1("Test","test_bucket","Bucket",25));
    assert(DirtyLib_RegisterTrailerOfferV1("Test","dozer","Stock",1)==0);
    assert(api->offer("Test","test_scoop","Scoop",100,1));
    assert(api->offer("Test","large_bucket","Stock attachment",100,1));
    service();
    assert(offer("dozer")->price==23 && state("test_trailer")==2 && count()==3);
    assert(rows[first+1].flags==0xabcd0102 && rows[first+2].flags==0x101);
    assert(!offer("test_bucket") && !offer("test_scoop") && !offer("large_bucket"));
    assert(!offer("wheel_loader") && !nativefamilies::providerState);
    auto storage=catalogue.begin;
    for(int i=0;i<50;++i) service();
    assert(storage==catalogue.begin && catalogue.end-storage==3 && count()==3);

    // A replacement shipment map can conflict even when the catalogue survived.
    auto trailer=shipment->right;
    assert(trailer && matches(trailer->key,"test_trailer"));
    assert(copy(*trailer->delivery.begin,"different",9));
    rows[first+1].flags=0x100;
    assert(api->price("Test","test_trailer",68));
    service();
    assert(rows[first+1].flags==0x100 && state("test_trailer")==1 && offer("test_trailer")->price==50);
    resetShipments();
    service();
    assert(count()==3 && state("test_trailer")==2 && offer("test_trailer")->price==68);
    assert(rows[first+1].flags==0x102);

    // A different mod cannot take over a previously bound item.
    assert(copy(imported[0].mod,"other",5));
    service();
    assert(!offer("rover") && state("rover")==1 && offer("test_trailer") && offer("dozer"));
    assert(copy(imported[0].mod,"pack",4));
    imported[0].definition=123;
    service();
    assert(offer("rover")->price==42 && state("rover")==2 && count()==3);
    catalogue={};
    rows[first+1].flags=0x100;
    service();
    assert(catalogue.end-catalogue.begin==3 && count()==3 && rows[first+1].flags==0x102);
    assert(offer("rover")->price==42 && offer("dozer")->price==23);
    assert(matches(imported[0].mod,"pack") && matches(imported[0].id,"rover"));
    assert(imported[0].definition==123 && !strcmp(rows[first].id,"rover"));
    auto& live=drops::records["rover"];
    live.definition=123;
    live.receipt.state=DIRTY_DROP_PUBLISHED;
    imported[0].definition=456;
    service();
    DirtyDropReceipt receipt{sizeof(receipt)};
    assert(!offer("rover") && state("rover")==1 && DirtyLib_DropStatusV1("rover",&receipt));
    assert(receipt.state==DIRTY_DROP_RESTART && offer("dozer"));
    imported[0].definition=123;
    service();
    assert(offer("rover") && state("rover")==2);
    drops::records.erase("rover");
    // The entry still belongs to this client when a profile disappears.
    rows[first+1].id=nullptr;
    service();
    assert(state("test_trailer")==1 && !offer("test_trailer") && offer("rover") && offer("dozer"));
    rows[first+1].id="test_trailer";
    service();
    assert(state("test_trailer")==2 && offer("test_trailer")->price==68 && count()==3);
    // Reload can also supply an existing native catalogue with reset prices.
    Offer replacement[3]{};
    const char* externalIds[]={"dozer","rover","test_trailer"};
    for (int i=0;i<3;++i) {
        assert(copy(replacement[i].id,externalIds[i],strlen(externalIds[i])));
        assert(copy(replacement[i].tagline,"Other publisher",15));
    }
    replacement[0].price=120000;
    replacement[1].price=10;
    replacement[2].price=50;
    catalogue={replacement,replacement+3,replacement+3};
    service();
    assert(catalogue.begin==replacement && count()==3);
    assert(offer("dozer")->price==23 && offer("rover")->price==42 && offer("test_trailer")->price==68);
    Offer duplicates[2]={*offer("rover"),*offer("rover")};
    auto previous=catalogue;
    catalogue={duplicates,duplicates+2,duplicates+2};
    assert(api->price("Test","rover",77));
    service();
    assert(state("rover")==1 && duplicates[0].price==42 && duplicates[1].price==42);
    catalogue=previous;
    service();
    assert(state("rover")==2 && offer("rover")->price==77);
    // An external catalogue owns its own rows, even when the IDs match.
    rows[first+1].id=nullptr;
    service();
    assert(state("test_trailer")==1 && offer("test_trailer")==&replacement[2]);
    assert(offer("rover")->price==77 && offer("dozer")->price==23 && count()==3);
    fleet(api);
    stationLayout=nullptr;
    puts("PASS staging3 offers, prices, shipments, categories, attachments, mod identity and reloads");
}
}
