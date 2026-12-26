#include "../src/station.cpp"
#include <cassert>


namespace game { void SetOfflineGameImage(uintptr_t); }
#include "station_27678834.hpp"
#include "model_pose_27397682.hpp"
#include "versioned_save_27397682.hpp"
namespace {
using namespace game::staging3;
constexpr char expectedRevision[]="b9b1e6c63227";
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
constexpr uintptr_t siteChecks[]={0x4122ba,0x40cf11,0x8f4770,0x90e680,0xcae540,0x10af970,0x20e5ae,0x1b4ffb0,0x20f1e5,0x213a94,0x1e3b1b,0x1e3b4c,0x38c69d,0x73b880,0x103d4a3,0x131224,0x5cd3a9};
constexpr uintptr_t diagnosticsChecks[]={0x111c169,0x111c1ab,0x111c226,0x3f71ae,0x3f71f8,0x208c38,0x208c7e,0x38c758};
constexpr uintptr_t machineryChecks[]={0x1b4fcb0,0x1e3b82,0x3f71ef,0x20e590,0x1e3b2c,0x1e3b5b,0x1e3b9a,0x1ca120,0x1ff170,0x4cb5d0,0x214018,0x21403a,0x214057,0x16b75a0,0x1c6ce0,0x1c6d04,0x1c6d32,0x1c80310};
constexpr uintptr_t grainsChecks[]={0xeea517,0xeea590,0xeea541,0xe9bb50,0xe9bb75,0xe9bbc0,0x11a07c0,0x137f1b0,0x137f1fd,0x137f210,0x137f222,0x1d47ac0,0xeea568};
constexpr uintptr_t poseChecks[]={0x492707,0x492724,0x492865,0x20a800,0x20a829,0x20a939,0x209008,0x209211,0x492483,0x208bbe};
constexpr uintptr_t savesChecks[]={0xef91c2,0x103d482,0x106f204,0x106f4bd};
constexpr uintptr_t dropsChecks[]={0x4afe80,0x4afe97,0x4b2b80,0x59d8d4,0x59d919,0x94b520,0x94b535,0x94b54f,0x369c4};
constexpr uintptr_t trailerChecks[]={0xed1fb0,0xed1fbb,0xed1fda,0xed1ff4,0x10390b8,0x10390c9};
constexpr uintptr_t volume=0x1d47ac0,expectedMachines=0x117f0,expectedStride=0x178;
#include "trailers_27427751.hpp"
#include "core_staging3.inl"
