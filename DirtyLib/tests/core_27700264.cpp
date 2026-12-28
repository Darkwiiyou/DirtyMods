#include "../src/station.cpp"
#include <cassert>


namespace game { void SetOfflineGameImage(uintptr_t); }
#include "station_27700264.hpp"
#include "model_pose_27397682.hpp"
#include "versioned_save_27397682.hpp"
namespace {
using namespace game::staging3;
constexpr char expectedRevision[]="d92831bb5c11";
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
constexpr uintptr_t siteChecks[]={0x42e7fa,0x429a11,0x8b6410,0x8cab60,0xc39920,0xff8760,0x1ebf9e,0x1a1d070,0x1ed395,0x1f3194,0x1cd00b,0x1cd03c,0x39f3a0,0x748890,0xf88d80,0x11ede4,0x5d0369};
constexpr uintptr_t diagnosticsChecks[]={0x106384a,0x10635c4,0x10638dd,0x413d6e,0x413db8,0x1e7547,0x1e758d,0x39f451};
constexpr uintptr_t machineryChecks[]={0x1a1cd70,0x1cd072,0x413daf,0x1ebf80,0x1cd01c,0x1cd04b,0x1cd08a,0x1afe20,0x1e5190,0x4e6fb0,0x1f3751,0x1f3773,0x1f3790,0x15dfd20,0x1ac670,0x1ac694,0x1ac6c2,0x1b24c80};
constexpr uintptr_t grainsChecks[]={0xe4d9c1,0xe4da31,0xe4d9e5,0xe0f450,0xe0f46c,0xe0f4b0,0x10d9700,0x12aaf70,0x12aafbd,0x12aafd0,0x12aafe2,0x1bf2380,0xe4da0a};
constexpr uintptr_t poseChecks[]={0x49fff3,0x4a0014,0x4a016e,0x200640,0x200669,0x200779,0x1e80ea,0x1e8319,0x49fd54,0x1e74b9};
constexpr uintptr_t savesChecks[]={0xe5d2bc,0xf88d5f,0xfba21b,0xfb9690};
constexpr uintptr_t dropsChecks[]={0x4c8a90,0x4c8aa7,0x4cc1bc,0x5b0b54,0x5b0b89,0x9092a0,0x9092b5,0x9092cf,0x332bf};
constexpr uintptr_t trailerChecks[]={0xe64d98,0xe64da3,0xe64dc3,0xe64ddf,0xf84d3f,0xf84d50};
constexpr uintptr_t volume=0x1bf2380,expectedMachines=0x11820,expectedStride=0x178;
#include "trailers_27427751.hpp"
#include "vehicle_services.hpp"
#include "core_staging3.inl"
