#include "../src/station.cpp"
#include <cassert>


namespace game { void SetOfflineGameImage(uintptr_t); }
#include "station_27634278.hpp"
#include "model_pose_27397682.hpp"
#include "versioned_save_27397682.hpp"
namespace {
using namespace game::staging3;
constexpr char expectedRevision[]="778e4f870e24";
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
constexpr uintptr_t siteChecks[]={0x40831a,0x403311,0x8dd630,0x8f8040,0xca5d30,0x10afd10,0x208f9e,0x1b66670,0x209bd5,0x20c754,0x1da9db,0x1daa0c,0x383fdd,0x7246c0,0x103ffe3,0x12cf84,0x5bde69};
constexpr uintptr_t diagnosticsChecks[]={0x111ec92,0x111ecd1,0x111ed4c,0x3ee16e,0x3ee1b8,0x201678,0x2016be,0x384098};
constexpr uintptr_t machineryChecks[]={0x1b66370,0x1daa42,0x3ee1af,0x208f80,0x1da9ec,0x1daa1b,0x1daa5a,0x1c3ec0,0x1f5df0,0x4c0cd0,0x20ccdf,0x20cd02,0x20cd1f,0x16ba4e0,0x1c08e0,0x1c0904,0x1c0932,0x1c97470};
constexpr uintptr_t grainsChecks[]={0xef5f6e,0xef5f8d,0xef5fbb,0xe93400,0xe93425,0xe93470,0x11a2910,0x1382830,0x1382868,0x138287b,0x1382892,0x1d61490,0xef5fe1};
constexpr uintptr_t poseChecks[]={0x4879c7,0x4879e4,0x487b25,0x2032b0,0x2032d9,0x2033f9,0x201a2a,0x201c4e,0x487743,0x2015f6};
constexpr uintptr_t savesChecks[]={0xee2836,0x103ffc2,0x10723c4,0x1072695};
constexpr uintptr_t dropsChecks[]={0x4a5470,0x4a5487,0x4a83c0,0x591d14,0x591d59,0x935ba0,0x935bb5,0x935bcf,0x31884};
constexpr uintptr_t trailerChecks[]={0xecf7cd,0xecf7d8,0xecf7f6,0xecf80d,0x103be79,0x103be8a};
constexpr uintptr_t volume=0x1d61490,expectedMachines=0x11870,expectedStride=0x178;
void checkTipperImage(uintptr_t base,uintptr_t preferred) {
    namespace t=dirtytipper::layout;
    const uintptr_t relocated=t::matchesImage(base,base)?base:preferred;
    assert(t::matchesImage(base,relocated));
    constexpr uintptr_t anchors[]={
        t::truckDrop,t::binDrop,t::placeTruck,t::physicsTick,t::physicsWorld,t::bodyPose,
        t::setBinPose,t::makeJoint,t::addJoint,t::removeJoint,
        0x359f49,0x359f5b,0x37cdeb,0x37cdfd,0x37dcee,0x37dd0c,0x37dd4f,0x37dd73,
        0x37ddcb,0x37de10,0x37de59,0x37de6e,0xcb8797,0xcb87b5,0x3599a2
    };
    std::vector<unsigned char> copy(imageSize);
    auto at=uintptr_t(copy.data());
    memcpy(copy.data(),reinterpret_cast<void*>(base),4096);
    for(auto r:anchors)memcpy(copy.data()+r,reinterpret_cast<void*>(base+r),32);
    for(auto slot:t::slots)*reinterpret_cast<uintptr_t*>(at+slot.address)=at+slot.target;
    assert(t::matchesImage(at,at));
    auto reject=[&](uintptr_t r){
        copy[r]^=1;
        assert(!t::matchesImage(at,at));
        copy[r]^=1;
    };
    for(auto r:anchors)reject(r);
    for(auto slot:t::slots)reject(slot.address);
    puts("PASS Tipper cradle, tailgate, physics, ownership and pose fields, rejected modified code and slots");
}
#include "trailers_27427751.hpp"
#include "core_staging3.inl"
