#include "../src/station.cpp"
#include <cassert>


namespace game { void SetOfflineGameImage(uintptr_t); }
#include "station_27601761.hpp"
#include "model_pose_27397682.hpp"
#include "versioned_save_27397682.hpp"
namespace {
using namespace game::staging3;
constexpr char expectedRevision[]="c0b48cb517ec";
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
constexpr uintptr_t siteChecks[]={0x401e9a,0x3fce91,0x8d5b70,0x8f0580,0xcaaef0,0x109b410,0x20749e,0x1b42db0,0x2080d5,0x20acb4,0x1d90db,0x1d910c,0x37e01d,0x71cc00,0x103a823,0x12cf84,0x5b4259};
constexpr uintptr_t diagnosticsChecks[]={0x10f8699,0x10f86d8,0x10f8753,0x3e7e6e,0x3e7eb8,0x1ffb78,0x1ffbbe,0x37e0d8};
constexpr uintptr_t machineryChecks[]={0x1b42ab0,0x1d9142,0x3e7eaf,0x207480,0x1d90ec,0x1d911b,0x1d915a,0x1c25c0,0x1f42f0,0x4ba7c0,0x20b23f,0x20b262,0x20b27f,0x16984a0,0x1befe0,0x1bf004,0x1bf032,0x1c73db0};
constexpr uintptr_t grainsChecks[]={0xf2b9de,0xf2b9fd,0xf2ba2b,0xead800,0xead81c,0xead860,0x1174d90,0x13607f0,0x1360828,0x136083b,0x1360852,0x1d3c350,0xf2ba51};
constexpr uintptr_t poseChecks[]={0x481647,0x481664,0x4817a5,0x2017b0,0x2017d9,0x2018f9,0x1fff2a,0x20014e,0x4813c3,0x1ffaf6};
constexpr uintptr_t savesChecks[]={0xf15806,0x103a802,0x106e724,0x106e9f6};
constexpr uintptr_t dropsChecks[]={0x49f110,0x49f127,0x4a2060,0x58b7d4,0x58b819,0x92dd90,0x92dda5,0x92ddbf,0x31884};
constexpr uintptr_t trailerChecks[]={0xefe0dd,0xefe0e8,0xefe106,0xefe11d,0x10366d9,0x10366ea};
constexpr uintptr_t volume=0x1d3c350,expectedMachines=0x135b0,expectedStride=0x178;
#include "trailers_27427751.hpp"
#include "core_staging3.inl"
