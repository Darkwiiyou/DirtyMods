#pragma once
namespace dirtytipper::layout {
struct Slot {uintptr_t address,target;};
constexpr size_t binId=0x1510, binPose=0x1520, binAttached=0x1580;
constexpr size_t hasTailgate=0x1420, tailgateLocked=0x166c;
constexpr size_t manager=0xd8, constraints=0x2a8;
}
#ifdef DIRTYLIB_27700264
#include "vehicle_services_27700264.h"
#elif defined(DIRTYLIB_27535554)
#include "vehicle_services_27535554.h"
#else
#error Select a supported DirtyLib build
#endif
namespace dirtytipper::layout {
inline bool matchesImage(uintptr_t base,uintptr_t relocated) {
    if(!base || !dirtycore::matchesImage(base))return false;
    for(auto slot:slots){
        uintptr_t actual{};
        if(!game::ReadAt(base+slot.address,actual) || actual!=relocated+slot.target)return false;
    }
    return tipperMatch(base);
}

// These calls belong to the game's physics thread. The fixed joint retains the
// relative pose measured at capture, including any allowed seating error.
struct Physics {
    uintptr_t (*world)(void*);
    Pose* (*pose)(Pose*,void*,unsigned);
    void (*place)(uintptr_t,void*,const Pose*);
    uintptr_t (*create)(void*,uintptr_t,uintptr_t);
    void (*add)(void*,uintptr_t);
    void (*remove)(uintptr_t,uintptr_t*,int);
};
inline Physics engine{};
inline void bind(uintptr_t base) {
    engine={reinterpret_cast<decltype(engine.world)>(base+physicsWorld),
            reinterpret_cast<decltype(engine.pose)>(base+bodyPose),
            reinterpret_cast<decltype(engine.place)>(base+setBinPose),
            reinterpret_cast<decltype(engine.create)>(base+makeJoint),
            reinterpret_cast<decltype(engine.add)>(base+addJoint),
            reinterpret_cast<decltype(engine.remove)>(base+removeJoint)};
}
inline uintptr_t body(void* world,uint32_t id) {
    uintptr_t system=engine.world(world), table{},ptr{};
    return system && game::ReadAt(system+manager,table) && table &&
           machineryadapter::profile::bodyOf(table,id,ptr) ? ptr : 0;
}
inline uintptr_t fixed(void* world,uintptr_t a,uintptr_t b) {
    // The stock hooklift uses the game's fixed constraint with automatic anchors.
    struct alignas(32) Settings {
        uintptr_t table;
        uint32_t refs,enabled;
        uint32_t reserved[3];
        float drawSize;
        uint64_t userData;
        uint32_t space;
        uint8_t autoAnchor;
        uint8_t pad[19];
        struct Frame { double point[4]; float x[4],y[4]; } frames[2];
    } settings{};
    static_assert(sizeof(Settings)==192 && offsetof(Settings,frames)==64);
    settings.table=image+jointTable;
    settings.enabled=1;
    settings.drawSize=1;
    settings.space=1;
    settings.autoAnchor=1;
    for(auto& f:settings.frames)f.x[0]=f.y[1]=1;
    const auto joint=engine.create(&settings,a,b);
    if(joint){
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(joint+8));
        engine.add(world,joint);
    }
    return joint;
}
inline void release(void* world,uintptr_t joint) {
    auto handle=joint;
    engine.remove(engine.world(world)+constraints,&handle,1);
    if(!InterlockedDecrement(reinterpret_cast<volatile LONG*>(joint+8)))
        reinterpret_cast<void(*)(uintptr_t)>((*reinterpret_cast<uintptr_t**>(joint))[1])(joint);
}
}
