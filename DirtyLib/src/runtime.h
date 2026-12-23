std::filesystem::path executablePath() {
    wchar_t file[32768]{};
    const auto size = GetModuleFileNameW(nullptr, file, 32768);
    return size && size < 32768 ? std::filesystem::path(file) : std::filesystem::path{};
}
bool fileSHA256(const std::filesystem::path& file, BYTE (&bytes)[32]) {
    std::ifstream stream(file,std::ios::binary);
    HCRYPTPROV provider{}; HCRYPTHASH hash{};
    if(!stream || !CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)) return false;
    bool ok=CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)!=0;
    char block[32768];
    while(ok && stream) {
        stream.read(block,sizeof(block));
        ok=CryptHashData(hash,reinterpret_cast<BYTE*>(block),static_cast<DWORD>(stream.gcount()),0)!=0;
    }
    DWORD length=sizeof(bytes);
    ok=ok && stream.eof() && !stream.bad() && CryptGetHashParam(hash,HP_HASHVAL,bytes,&length,0) && length==32;
    if(hash) CryptDestroyHash(hash);
    CryptReleaseContext(provider,0);
    return ok;
}
bool fileMatches(const std::filesystem::path& file, const BYTE (&expected)[32]) {
    BYTE bytes[32];
    return fileSHA256(file,bytes) && !memcmp(bytes,expected,32);
}
bool executableMatches(const BYTE (&expected)[32]) {
    return fileMatches(executablePath(), expected);
}
const char* verifyCore(const std::filesystem::path& exe, const std::filesystem::path& pack) {
    if (!game::Known() || !game::B().core_only)
        return "Staging3 revision or code check failed";
    if (!fileMatches(exe, game::staging3::exeHash))
        return "Executable missing or SHA-256 mismatch";
    if (!fileMatches(pack, game::staging3::packHash))
        return "data.pack missing or SHA-256 mismatch";
    return nullptr;
}
bool exactExecutable() {
    const BYTE expected[]={0xbd,0xe0,0x71,0x01,0x2d,0xc9,0xfd,0x1d,0xff,0x41,0xeb,0xf5,0xcc,0x85,0xc1,0x08,0x62,0xaa,0x9f,0x96,0x00,0xdb,0x34,0x78,0xd3,0xd0,0x45,0x48,0x79,0x15,0xf1,0x6f};
    return executableMatches(expected);
}
bool stationExecutable() {
    const BYTE stationOnlyHash[]={0x66,0x9f,0x09,0xa3,0x62,0x7b,0x38,0xe7,0xca,0x06,0x11,0x9b,0x6f,0x39,0xa6,0x22,0x01,0x42,0xea,0x0d,0xd7,0xd4,0x17,0xcf,0x27,0x65,0xd5,0x31,0x29,0x1c,0x73,0xe1};
    return executableMatches(stationOnlyHash);
}
bool staging14317Executable() {
    const BYTE staging14317Hash[]={0x85,0x55,0x12,0x23,0x14,0xab,0x4b,0x2a,0x00,0xa3,0x54,0x05,0x32,0x56,0x1a,0x20,0xbf,0xd7,0x1c,0x67,0x57,0xa6,0x11,0x95,0x2c,0xdb,0x72,0xa0,0x08,0xf2,0xfc,0xbd};
    return executableMatches(staging14317Hash);
}
bool latestExecutable() {
    const BYTE latestHash[]={0x75,0x91,0xb6,0xba,0x38,0xa7,0x80,0xc3,0x49,0xa2,0xe4,0xf7,0x3e,0x5a,0x85,0xc4,0x15,0xec,0x53,0x69,0xa7,0x8e,0x1a,0xa2,0x4f,0xbd,0x98,0x8f,0xd9,0xfd,0xc4,0x81};
    return executableMatches(latestHash);
}
// DirtyTools restores a temporary Free toggle by old buffer and index.
// Defer writes while that table is zeroed. A configured free profile stays writable.
bool transientFree(const Vector<Offer>* table,bool startupFree) {
    if(startupFree || !validOffers(table) || !table->begin || table->begin==table->end)return false;
    return std::all_of(table->begin,table->end,[](const Offer& row){return row.price==0;});
}
void service() {
    if (!stationLayout) return;
    if(nativeReady || dirtyvehicles::staging) dirtyvehicles::maintain();
    static bool triedAxes=false;
    if(nativeReady && !triedAxes && (axesActive || gradeWanted)) {
        triedAxes=true;
        bool ok=ensureAxisProvider(); dirtyvehicles::axisProvider=ok?1:-1;
        if(logFile){fprintf(logFile,"Vehicle controls: %s\n",ok?"attached":"unavailable (slot occupied)"); fflush(logFile);}
    }
    static bool triedTracks=false;
    if (nativeReady && (gradeWanted || dt10tracks::observerCount.load()) && !triedTracks) {
        triedTracks=true;
        bool ok=dt10tracks::install(); dirtyvehicles::poseProvider=ok?1:-1;
        if(logFile){fprintf(logFile,"Vehicle model / DT10 track renderer: %s\n",ok?"ready":"unavailable"); fflush(logFile);}
    }
    const bool staging3 = stationLayout->build == game::staging3::steamBuild;
    if (staging3) {
        std::lock_guard guard(registryLock);
        if (listings.empty() && !drops::enabled()) return;
    }
    auto board=stationBoard();
    auto raw=board.rows ? reinterpret_cast<Vector<Offer>*(*)()>(image+stationLayout->catalogue)() : nullptr;
    Vector<Offer> view{};
    auto table=raw;
    if (stationLayout->counted) {
        if (!decodeRows(raw,1024,view)) return;
        table=&view;
    }
    const bool defer=GetModuleHandleW(L"DirtyTools.dll") && transientFree(table,false) && !freeProfile();
    if(board.rows && validOffers(table) && !defer && stagingStation() && drops::enabled()){
        drops::scan(board);
        if(stationLayout->counted && !decodeRows(raw,1024,view))return;
        // Refresh once per batch, outside the registry lock.
        if(staging3 && drops::controlsPending){
            dirtyvehicles::World world;
            if(!game::Session() || dirtyvehicles::currentWorld(world))
                drops::refreshCabControls(image,reinterpret_cast<void(*)()>(image+site3::refreshControls));
        }
    }
    // An accepted import can replace both the registry and the catalogue.
    const auto items = staging3 && board.rows ? profileItems() : Vector<VehicleItem>{};
    std::lock_guard guard(registryLock);
    bool checkedFree=false, free=false;
    for(auto& pair:listings) {
        auto& row=pair.second;
        BoardRow* target = nullptr;
        const char* status = nullptr;
        if (staging3) {
            status = station3::prepare(row,board,items,target,table,defer);
            if(!status && row.trailer && dirtyvehicles::staging && !nativefamilies::prepareTrailers())
                status="trailer provider unavailable";
        }
        else if(!registered(board,row.id.c_str()) || (row.trailer && !isProfileItem(row.id.c_str())))
            status="waiting for vehicle on the native board";
        else if(!drops::stillRegistered(row.id)) status="vehicle definition replaced, restart required";
        if (!status && !validOffers(table)) status="catalogue unavailable";
        if (!status && !row.pending && findOffer(*table,row.id.c_str())) {
            // A replaced shipment map can be independent of the catalogue.
            if(row.delivery && !addDelivery(row.id.c_str())) status="shipment conflict";
        } else if(!status && defer) status="waiting for temporary Free prices to be restored";
        else if(!status) {
            if(!checkedFree) {free=freeProfile(); checkedFree=true;}
            if(!mergeOffer(table,row,free,false,row.delivery)) status="offer or shipment unavailable";
            else if (staging3) row.appliedPrice = free ? 0.f : row.price;
        }
        row.pending = status != nullptr;
        if (!status) {
            status = "applied";
            if (row.trailer) {
                if (!staging3) registered(board,row.id.c_str(),true);
                else if ((target->flags & 0xffu) != 2u) target->flags = (target->flags & ~0xffu) | 2u;
            }
        }
        if(row.lastStatus!=status) {
            row.lastStatus=status;
            if(logFile){fprintf(logFile,"%s / %s: %s\n",row.owner.c_str(),row.id.c_str(),status); fflush(logFile);}
        }
    }
    if(stationLayout->counted) encodeRows(raw,view);
    if(!staging3 && board.rows && !defer) publishProfileOffers(board);
}
LRESULT CALLBACK onMessage(int code,WPARAM w,LPARAM l) {
    if(code==HC_ACTION && w==PM_REMOVE && l && reinterpret_cast<MSG*>(l)->message==WM_QUIT)
        dirtycontroller::quit();
    if(code==HC_ACTION && w==PM_REMOVE && !running) {
        dirtyvehicles::messageThread=GetCurrentThreadId();
        running=true;
        runtimeadapter::poll();
        modactions::dispatch();
        static ULONGLONG next=0;
        if(GetTickCount64()>=next) { next=GetTickCount64()+250; service(); }
        running=false;
    }
    return CallNextHookEx(nullptr,code,w,l);
}
DWORD WINAPI start(void*) {
    _wfopen_s(&logFile,(settingsFile().parent_path()/L"DirtyLib.log").c_str(),L"w");
    auto crt=GetModuleHandleW(L"ucrtbase.dll");
    allocate=reinterpret_cast<void*(*)(size_t)>(GetProcAddress(crt,"malloc"));
    release=reinterpret_cast<void(*)(void*)>(GetProcAddress(crt,"free"));
    if (dirtycore::candidate) {
        const auto exe = executablePath();
        dirtycore::failure = verifyCore(exe, exe.parent_path() / L"data.pack");
        if (!dirtycore::failure && station3::select(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))) &&
            site3::matches(image)) {
            dirtygear::installProfile=&machineryadapter::installProfileGear;
            site3::poseEnabled=site3::poseMatch(image);
            if(!site3::poseEnabled)Log("Staging3 model poses disabled by layout check");
            site3::diagnosticsEnabled=site3::diagnosticsMatch(image);
            if(!site3::diagnosticsEnabled)Log("Staging3 wheel diagnostics disabled by layout check");
            site3::machineryEnabled=site3::diagnosticsEnabled && site3::machineryMatch(image);
            if(!site3::machineryEnabled)Log("Staging3 machinery disabled by layout check");
            if(site3::transfersMatch(image))dirtymaterials::stagingGrains=dirtymaterials::grainProfile(image,true);
            else Log("Staging3 material transfers disabled by layout check");
            game::staging3::siteEnabled=true;
            dirtyvehicles::staging=true;
            runningGearReady=true;
            site3::savesEnabled=site3::importsMatch(image) && site3::savesMatch(image);
            if(!site3::savesEnabled) Log("Staging3 revision replay and import disabled by layout check");
            drops::active=site3::savesEnabled && setting("DirtyLib","VehicleDrops",1)==1;
            if(drops::enabled()){
                auto name=L"Local\\DirtyLib.VehicleDrops.v1."+std::to_wstring(GetCurrentProcessId());
                static HANDLE ready=CreateEventW(nullptr,TRUE,TRUE,name.c_str());
                if(!ready) Log("Unable to signal vehicle drop readiness to installers");
            }
        }
    } else if(allocate && release){
        if(buildMatch(station67753) && exactExecutable()){
            stationLayout=&station67753;
            nativeReady=true;
        }else if(buildMatch(station45207) && latestExecutable()){
            stationLayout=&station45207;
            dirtyvehicles::staging=true;
            drops::active=setting("DirtyLib","VehicleDrops",1)==1;
            if(drops::enabled()) {
                // Only this running process can attest that it selected the drop adapter.
                // Keep the event alive for the lifetime of the game, including site changes.
                auto name=L"Local\\DirtyLib.VehicleDrops.v1."+std::to_wstring(GetCurrentProcessId());
                static HANDLE ready=CreateEventW(nullptr,TRUE,TRUE,name.c_str());
                if(!ready) Log("Unable to signal vehicle drop readiness to installers");
            }
        }else if(buildMatch(station14317) && staging14317Executable()){
            stationLayout=&station14317;
            dirtyvehicles::staging=true;
            drops::active=setting("DirtyLib","VehicleDrops",1)==1;
            if(drops::enabled()) {
                auto name=L"Local\\DirtyLib.VehicleDrops.v1."+std::to_wstring(GetCurrentProcessId());
                static HANDLE ready14317=CreateEventW(nullptr,TRUE,TRUE,name.c_str());
                if(!ready14317) Log("Unable to signal vehicle drop readiness to installers");
            }
            runningGearReady=true;
        }else if(buildMatch(station90801) && stationExecutable()){
            stationLayout=&station90801;
            runningGearReady=true;
        }
    }
    runtimeadapter::initialize();
    if(dirtycore::selected)SetEvent(dirtycore::selected);
    if (dirtycore::candidate) {
        if (dirtycore::failure) {
            Log("DirtyLib core disabled: %s", dirtycore::failure);
            if (logFile) fflush(logFile);
            return 0;
        }
        Log("%u core verified. Solo site %s. Live import %s. Station %s.", selectedBuild(),
            dirtyvehicles::staging?"selected":"disabled", drops::enabled()?"enabled":"disabled",
            stationLayout ? "selected" : "disabled (layout or allocator unavailable)");
        if (logFile) fflush(logFile);
    }
    else if(stationLayout==&station45207)Log("27345207 station selected; running gear unavailable");
    else if(stationLayout==&station14317)Log("27314317 station, running gear and solo site adapter selected; native post-springs unavailable");
    else if(stationLayout==&station90801)Log("27290801 station and running gear ready; general simulation unavailable");
    else if(logFile){fprintf(logFile,"27267753 station and vehicle adapter: %s\n",nativeReady?"ready":"disabled"); fflush(logFile);}
    for(;;) {
        DWORD thread{}; EnumWindows(gameWindow,reinterpret_cast<LPARAM>(&thread));
        if(thread && (windowHook=SetWindowsHookExW(WH_GETMESSAGE,onMessage,nullptr,thread))) {
            // Wake a quiet SDL message loop to process late registrations.
            while(PostThreadMessageW(thread,WM_NULL,0,0)) Sleep(250);
            UnhookWindowsHookEx(windowHook);
        }
        Sleep(200);
    }
    return 0;
}
int gradePanel(int toggle) {
    auto pulse=gradePulse.load(), now=GetTickCount64();
    if(!pulse || now-(pulse>>2)>=400) return 0;
    if(toggle) toggleRequest.store(now);
    return int(pulse&3);
}
int offerState(const char* owner,const char* id) {
    if(!dirtycore::acceptsListings() || !identifier(owner)||!identifier(id)) return 0;
    std::lock_guard guard(registryLock);
    auto it=listings.find(id);
    if(it==listings.end() || it->second.owner!=owner) return 0;
    return it->second.pending ? 1 : 2;
}
void enableGrade() { if (!dirtycore::candidate) gradeWanted=true; }
}
extern "C" __declspec(dllexport) const DirtyApi* DirtyLib_GetAPI(uint32_t version) {
    static const DirtyApi api={sizeof(DirtyApi),1,registerOffer,setPrice,registerMenu,setting,saveSetting,openMenu,gradePanel,registerAxis,enableGrade,offerState};
    return version==1 ? &api : nullptr;
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        self=h; DisableThreadLibraryCalls(h);
        dirtycore::candidate = dirtycore::matchesImage(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
        if(dirtycore::candidate)dirtycore::selected=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        if(auto worker=CreateThread(nullptr,0,start,nullptr,0,nullptr)) CloseHandle(worker);
    }
    return TRUE;
}

