// Included inside the station adapter namespace, after vehicles.h.
namespace runtimeadapter {
dirtyruntime::Events events;
dirtyruntime::Events observed;
std::atomic<bool> initialized{false};
dirtyruntime::SpringHook::Function original=nullptr;
std::atomic<bool> installed{false};
#ifdef DIRTYLIB_VEHICLE_FIXTURE
bool fixtureFocus=true;
bool focused() {return fixtureFocus;}
#else
bool focused() {
    DWORD pid=0;const auto window=GetForegroundWindow();
    return window && GetWindowThreadProcessId(window,&pid) && pid==GetCurrentProcessId();
}
#endif
dirtyruntime::Observation observation(bool roster) {
    dirtyruntime::Observation out;
    dirtyvehicles::World world;
    if(!dirtyvehicles::currentWorld(world)){
        if(roster)dirtyvehicles::updateWorld({},0);
        return out;
    }
    out.session=world.session;out.walker=world.walker;out.path=world.path;
    out.tick=world.tick;out.active=true;out.focused=focused();
    if(roster) {
        dirtyvehicles::updateWorld(std::move(world),game::MachineCount());
        for(unsigned i=0;i<dirtyvehicles::slots.size();++i)
            if(auto row=dirtyvehicles::refresh(i))out.roster.push_back(row->info.handle);
        out.seat=dirtyvehicles::seat();
    }
    return out;
}
void springs(uintptr_t site) {
    original(site);
    if(!installed)return;
    // Never dispatch against a guessed session or from a worker thread. The
    // terrain service still owns its own synchronization and transaction rules.
    try {
        game::Update();
        if(!game::OnMainThread())return;
        dirtyvehicles::messageThread=GetCurrentThreadId();
        auto current=observation(true);
        if(current.session!=site)current={};
        events.observe(std::move(current));
    } catch(...) {Log("DirtyLib simulation observation failed");}
}
bool attachStaging3(){
    // Both paths in the simulation loop call the same springs pass just before
    // the next phase. Check the two pairs before attaching at the common entry.
#ifdef DIRTYLIB_27700264
    constexpr unsigned char head[]={0x53, 0x48, 0x81, 0xec, 0x90, 0x00, 0x00, 0x00, 0xc5, 0xf8, 0x11, 0x74, 0x24, 0x50};
#else
    constexpr unsigned char head[]={0x41,0x57,0x41,0x56,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x83,0xc4,0x80};
#endif
#ifdef DIRTYLIB_27700264
    return site3::bytes(image,0xe514a4,"\xe8\xa7\x2f\xe0\xff\x4c\x89\xf1\xe8\x4f\x98\xe0\xff") &&
           site3::bytes(image,0xe54317,"\xe8\x34\x01\xe0\xff\x4c\x89\xf1\xe8\xdc\x69\xe0\xff") &&
#elif defined(DIRTYLIB_27678834)
    return site3::bytes(image,0xeee702,"\xe8\x29\x67\xdd\xff\x48\x89\xd9\xe8\x31\xa9\xdd\xff") &&
           site3::bytes(image,0xef143b,"\xe8\xf0\x39\xdd\xff\x48\x89\xd9\xe8\xf8\x7b\xdd\xff") &&
#elif defined(DIRTYLIB_27634278)
    return site3::bytes(image,0xef9182,"\xe8\x69\x35\xdc\xff\x48\x89\xd9\xe8\x71\x77\xdc\xff") &&
           site3::bytes(image,0xefbe10,"\xe8\xdb\x08\xdc\xff\x48\x89\xd9\xe8\xe3\x4a\xdc\xff") &&
#elif defined(DIRTYLIB_27601761)
    return site3::bytes(image,0xf2f6bf,"\xe8\x0c\x1d\xda\xff\x48\x89\xd9\xe8\x84\x5e\xda\xff") &&
           site3::bytes(image,0xf32304,"\xe8\xc7\xf0\xd9\xff\x48\x89\xd9\xe8\x3f\x32\xda\xff") &&
#elif defined(DIRTYLIB_27535554)
    return site3::bytes(image,0xfac204,"\xe8\x67\x1b\xd9\xff\x48\x89\xd9\xe8\x7f\x53\xd9\xff") &&
           site3::bytes(image,0xfaed43,"\xe8\x28\xf0\xd8\xff\x48\x89\xd9\xe8\x40\x28\xd9\xff") &&
#elif defined(DIRTYLIB_27397682)
    return site3::bytes(image,0xfc8524,"\xe8\x07\xd8\xd7\xff\x48\x89\xd9\xe8\x5f\x40\xd8\xff") &&
           site3::bytes(image,0xfcab49,"\xe8\xe2\xb1\xd7\xff\x48\x89\xd9\xe8\x3a\x1a\xd8\xff") &&
#else
    return site3::bytes(image,0xfdc264, "\xe8\x87\x96\xd7\xff\x48\x89\xd9\xe8\xdf\xfe\xd7\xff") &&
           site3::bytes(image,0xfde899, "\xe8\x52\x70\xd7\xff\x48\x89\xd9\xe8\xaa\xd8\xd7\xff") &&
#endif
           dirtyrelay::install(image,site3::springsPass,head,8,springs,original);
}
void initialize() {
    const bool solo=nativeReady||dirtyvehicles::staging;
    observed.availability(solo?DIRTY_RUNTIME_READY:DIRTY_RUNTIME_UNSUPPORTED,
        solo?"Game-thread observation only":"Solo site adapter unavailable");
    if(dirtycore::candidate && solo) {
        installed=attachStaging3();
        events.availability(installed?DIRTY_RUNTIME_READY:DIRTY_RUNTIME_CONFLICT,
            installed?"Native post-springs phase ready":"Staging3 simulation routine changed or in use");
        Log("Staging3 simulation events: %s",installed?"ready":"routine changed or in use");
        initialized=true;
        return;
    }
    if(!nativeReady){
        events.availability(DIRTY_RUNTIME_UNSUPPORTED,"Unsupported executable; simulation service disabled");
        initialized=true;
        return;
    }
    original=reinterpret_cast<dirtyruntime::SpringHook::Function>(image+dirtyruntime::SpringHook::routine);
    installed=dirtyruntime::SpringHook::install(image,springs);
    events.availability(installed?DIRTY_RUNTIME_READY:DIRTY_RUNTIME_CONFLICT,
        installed?"Native post-springs phase ready":dirtyruntime::SpringHook::failure);
    initialized=true;
    Log("DirtyLib simulation phase: %s",installed?"ready":dirtyruntime::SpringHook::failure);
}
void poll() {
    // Message polling also runs while a paused site has no physics ticks.
    dirtyvehicles::releaseUnfocused();
    if(installed && game::OnMainThread())events.observe(observation(false),false);
    static ULONGLONG next=0;
    auto now=GetTickCount64();
    if(now<next||(!nativeReady&&!dirtyvehicles::staging)||!observed.subscribed())return;
    next=now+8;
    try {
        auto current=observation(true);
        if(game::OnMainThread())observed.observe(std::move(current),true,true);
    }catch(...){Log("DirtyLib lifecycle observation failed");}
}
uint64_t subscribeTo(dirtyruntime::Events& target,const char* owner,const char* id,DirtyRuntimeCallback callback,void* context) {
    if(!callback || (dirtycore::candidate && (!dirtycore::awaitSite() || (&target==&events && !installed))))return 0;
    // Registered code remains valid until process exit, even if an external
    // loader attempts FreeLibrary. Unsubscribe releases the context, not the DLL.
    HMODULE module{};
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(callback),&module))return 0;
    return target.subscribe(owner,id,callback,context);
}
uint64_t subscribe(const char* owner,const char* id,DirtyRuntimeCallback callback,void* context) {
    return subscribeTo(events,owner,id,callback,context);
}
uint64_t observeSite(const char* owner,const char* id,DirtyRuntimeCallback callback,void* context) {
    return subscribeTo(observed,owner,id,callback,context);
}
int unsubscribe(const char* owner,uint64_t token){return events.unsubscribe(owner,token);}
int status(DirtyRuntimeStatus* out){return events.status(out);}
}
