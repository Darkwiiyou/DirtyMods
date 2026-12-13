// Included inside the station adapter namespace, after vehicles.h.
namespace runtimeadapter {
dirtyruntime::Events events;
dirtyruntime::Events observed;
std::atomic<bool> initialized{false};
dirtyruntime::SpringHook::Function original=nullptr;
std::atomic<bool> installed{false};
bool focused() {
    DWORD pid=0;const auto window=GetForegroundWindow();
    return window && GetWindowThreadProcessId(window,&pid) && pid==GetCurrentProcessId();
}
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
void initialize() {
    const bool solo=nativeReady||dirtyvehicles::staging;
    observed.availability(solo?DIRTY_RUNTIME_READY:DIRTY_RUNTIME_UNSUPPORTED,
        solo?"Game-thread observation only":"Solo site adapter unavailable");
    initialized=true;
    if(!nativeReady){events.availability(DIRTY_RUNTIME_UNSUPPORTED,"Unsupported executable; simulation service disabled");return;}
    original=reinterpret_cast<dirtyruntime::SpringHook::Function>(image+dirtyruntime::SpringHook::routine);
    installed=dirtyruntime::SpringHook::install(image,springs);
    events.availability(installed?DIRTY_RUNTIME_READY:DIRTY_RUNTIME_CONFLICT,
        installed?"Native post-springs phase ready":dirtyruntime::SpringHook::failure);
    Log("DirtyLib simulation phase: %s",installed?"ready":dirtyruntime::SpringHook::failure);
}
void poll() {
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
    if(!callback)return 0;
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
