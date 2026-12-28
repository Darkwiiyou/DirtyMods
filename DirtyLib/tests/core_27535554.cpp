#include "../src/station.cpp"
#include <cassert>


namespace game { void SetOfflineGameImage(uintptr_t); }
#include "station_27535554.hpp"
#include "model_pose_27397682.hpp"
#include "versioned_save_27397682.hpp"
namespace {
using namespace game::staging3;
constexpr char expectedRevision[]="8bc760ee0dcf";
}
namespace stationTest {
void countedService(const DirtyApi* api) {
    StationLayout fixture{0,0,(uintptr_t)offers,(uintptr_t)deliveries,(uintptr_t)board,
        (uintptr_t)insert,(uintptr_t)items,(uintptr_t)&ready,0x30,game::staging3::steamBuild,true};
    stationLayout=&fixture;
    allocate=malloc;
    release=free;
    ready=1;
    listings.clear();
    resetShipments();
    rows[first]={"counted",nullptr,nullptr,0x100};
    assert(copy(imported[0].id,"counted",7) && copy(imported[0].mod,"mod",3));
    imported[0].definition=1;
    Counted<VehicleItem> raw{imported,1,6};
    memcpy(&registry.items,&raw,sizeof raw);
    assert(api->offer("Test","counted","Counted",40,1));
    service();
    Counted<Offer> offersOut{};
    memcpy(&offersOut,&catalogue,sizeof offersOut);
    assert(offersOut.data && offersOut.count==1 && offersOut.capacity==1 && offersOut.data->price==40);
    assert(count()==2 && seed.left);
    Counted<GameString> delivery{};
    memcpy(&delivery,&seed.left->delivery,sizeof delivery);
    assert(delivery.count==1 && delivery.capacity==1 && matches(*delivery.data,"counted"));
    assert(api->price("Test","counted",25));
    service();
    assert(offersOut.data->price==25 && count()==2);
    Vector<Offer> view{};
    offersOut.count=2;
    assert(!decodeRows(&offersOut,1024,view));
    offersOut.capacity=SIZE_MAX;
    assert(!decodeRows(&offersOut,1024,view));
    ready=0; reads=0; rows[first]={}; registry.items={}; catalogue={}; listings.clear();
    stationLayout=nullptr;
    puts("PASS counted vehicle items, offers, shipment, reprice and invalid capacities");
}
}
namespace {
constexpr uintptr_t siteChecks[]={0x3ee27a,0x3e9411,0x8f9fb0,0x9149c0,0xd19d00,0x1112b90,0x211fe5,0x1bd0400,0x212c07,0x2151a4,0x1e634b,0x1e637c,0x373ed0,0x72cf80,0x10b3813,0x139104,0x5b51d9};
constexpr uintptr_t diagnosticsChecks[]={0x3d7338,0x3d7383,0x20ae12,0x20ae58,0x373f8e};
constexpr uintptr_t machineryChecks[]={0x1bd0100,0x1e63b2,0x3d737a,0x211fcb,0x1e635c,0x1e638b,0x1e63ca,0x1d2e40,0x201590,0x4b1ca0,0x21572d,0x21574d,0x21576a,0x170b120,0x1cf910,0x1cf934,0x1cf962,0x1cfa990};
constexpr uintptr_t grainsChecks[]={0xfa88be,0xfa88dd,0xfa890b,0xf222e0,0xf222fc,0xf22340,0x11e9140,0x13d3730,0x13d3768,0x13d377b,0x13d3792,0x1e07180,0xfa8931};
constexpr uintptr_t poseChecks[]={0x45dc2d,0x45dc4c,0x45dda5,0x20c5a0,0x20c5c9,0x20c6d9,0x20b1e7,0x20b3f3,0x45d9b1,0x20ad92};
constexpr uintptr_t savesChecks[]={0xf9396a,0x10b37f2,0x10e67c4,0x10e6a7b};
constexpr uintptr_t dropsChecks[]={0x4944a0,0x4944b7,0x498775,0x583804,0x583849,0x94e9d0,0x94e9e5,0x94e9ff,0x34f94};
constexpr uintptr_t trailerChecks[]={0xf7d9e9,0xf7d9f4,0xf7da10,0xf7da24,0x10afaa8,0x10afab9};
constexpr uintptr_t volume=0x1e07180,expectedMachines=0x15760,expectedStride=0x178;
#include "trailers_27427751.hpp"
#include "vehicle_services.hpp"
#include "core_staging3.inl"
