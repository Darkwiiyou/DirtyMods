#pragma once
// Staging4, 778e4f870e24. Check every entry before installing the first callback.
namespace dirtytipper::layout {
constexpr uintptr_t truckDrop=0x1c7580, binDrop=0x359850, placeTruck=0x216000, physicsTick=0x4c6150;
constexpr uintptr_t physicsWorld=0x4c0cd0, bodyPose=0x4c3240, setBinPose=0x364180;
constexpr uintptr_t jointTable=0x1e96590, makeJoint=0x172fa20, addJoint=0x4bec50, removeJoint=0x1726960;
constexpr size_t binId=0x1510, binPose=0x1520, binAttached=0x1580;
constexpr size_t hasTailgate=0x1420, tailgateLocked=0x166c;
constexpr size_t manager=0xd8, constraints=0x2a8;
constexpr unsigned char truckHead[]={0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x28,0x48,0xc7,0x81,0xd8};
constexpr unsigned char binHead[]={0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x48,0x48,0x8d,0x81,0x90,0x15,0,0};
constexpr unsigned char placeHead[]={0x56,0x53,0x48,0x81,0xec,0x38,2,0,0,0xc5,0xf8,0x11,0xb4,0x24,0x90,1,0,0};
constexpr unsigned char tickHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x88,0,0,0};

struct Slot {uintptr_t address,target;};
constexpr Slot slots[]={
    {site3::vehicleTable+2*8,truckDrop}, {site3::vehicleTable+77*8,placeTruck},
    {site3::tipperTable+2*8,binDrop}, {site3::tipperTable+4*8,0x359f40},
    {0x1e6bd30,jointTable-16}, {jointTable+6*8,makeJoint}
};
inline bool matchesImage(uintptr_t base,uintptr_t relocated) {
    if(!base || !dirtycore::matchesImage(base))return false;
    for(auto slot:slots){
        uintptr_t actual{};
        if(!game::ReadAt(base+slot.address,actual) || actual!=relocated+slot.target)return false;
    }
    using site3::bytes;
    return !memcmp(reinterpret_cast<void*>(base+truckDrop),truckHead,sizeof truckHead) &&
        !memcmp(reinterpret_cast<void*>(base+binDrop),binHead,sizeof binHead) &&
        !memcmp(reinterpret_cast<void*>(base+placeTruck),placeHead,sizeof placeHead) &&
        !memcmp(reinterpret_cast<void*>(base+physicsTick),tickHead,sizeof tickHead) &&
        bytes(base,physicsWorld,"\x48\x8b\x41\x28\x48\x8b\x40\x38\xc3") &&
        bytes(base,bodyPose,"\x56\x53\x48\x81\xec\xa8\x00\x00\x00\x48\x8b\x42\x28\x48\x8b\x50") &&
        bytes(base,setBinPose,"\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xa8\x01\x00\x00") &&
        bytes(base,makeJoint,"\x57\x56\x53\x48\x81\xec\xd0\x00\x00\x00\xc5\xf8\x11\x74\x24\x30") &&
        bytes(base,addJoint,"\x48\x83\xec\x38\x48\x8b\x02\x48\x8b\x40\x10\x49\x89\xc8") &&
        bytes(base,removeJoint,"\x55\x57\x56\x53\x48\x83\xec\x38\x48\x89\xce\x48\x8d\x49\x18") &&
        // Stock Tipper pose sync, then hooklift ownership and fixed joint operations.
        bytes(base,0x359f49,"\x44\x8b\x81\x10\x15\x00\x00") &&
        bytes(base,0x359f5b,"\xe8\xe0\x92\x16\x00\xc5\xfe\x6f\x44\x24\x20\xc5\xfe\x7f\x83\x20\x15\x00\x00") &&
        bytes(base,0x37cdeb,"\xc6\x86\x80\x15\x00\x00\x01") &&
        bytes(base,0x37cdfd,"\x48\x89\x9e\x68\x10\x00\x00") &&
        // Native gate check, lock toggle and Tipper physics read.
        bytes(base,0xcb8797,"\x80\xb9\x20\x14\x00\x00\x00") &&
        bytes(base,0xcb87b5,"\x80\xb1\x6c\x16\x00\x00\x01") &&
        bytes(base,0x3599a2,"\x80\xbb\x6c\x16\x00\x00\x00") &&
        bytes(base,0x37dcee,"\x48\x8b\x05\x3b\xe0\xae\x01") &&
        bytes(base,0x37dd0c,"\xc7\x41\x28\x01\x00\x00\x00\xc6\x41\x2c\x01") &&
        bytes(base,0x37dd4f,"\x48\x8b\x80\xd8\x00\x00\x00") &&
        bytes(base,0x37dd73,"\x39\x8a\x80\x00\x00\x00") &&
        bytes(base,0x37ddcb,"\xe8\x50\x1c\x3b\x01") &&
        bytes(base,0x37de10,"\xe8\x3b\x0e\x14\x00") &&
        bytes(base,0x37de59,"\x48\x8d\x88\xa8\x02\x00\x00") &&
        bytes(base,0x37de6e,"\xe8\xed\x8a\x3a\x01");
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
