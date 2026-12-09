bool exactExecutable() {
    wchar_t file[32768]{};
    if(!GetModuleFileNameW(nullptr,file,32768)) return false;
    std::ifstream stream(std::filesystem::path(file),std::ios::binary);
    HCRYPTPROV provider{}; HCRYPTHASH hash{};
    if(!stream || !CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)) return false;
    bool ok=CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)!=0;
    char block[32768];
    while(ok && stream) {
        stream.read(block,sizeof(block));
        ok=CryptHashData(hash,reinterpret_cast<BYTE*>(block),static_cast<DWORD>(stream.gcount()),0)!=0;
    }
    BYTE bytes[32]; DWORD length=sizeof(bytes);
    ok=ok && stream.eof() && CryptGetHashParam(hash,HP_HASHVAL,bytes,&length,0) && length==32;
    if(hash) CryptDestroyHash(hash);
    CryptReleaseContext(provider,0);
    const BYTE expected[]={0xbd,0xe0,0x71,0x01,0x2d,0xc9,0xfd,0x1d,0xff,0x41,0xeb,0xf5,0xcc,0x85,0xc1,0x08,0x62,0xaa,0x9f,0x96,0x00,0xdb,0x34,0x78,0xd3,0xd0,0x45,0x48,0x79,0x15,0xf1,0x6f};
    return ok && !memcmp(bytes,expected,32);
}
void service() {
    if (!nativeReady) return;
    dirtyvehicles::maintain();
    static bool triedAxes=false;
    if(!triedAxes && (axesActive || gradeWanted)) {
        triedAxes=true;
        bool ok=ensureAxisProvider();
        if(logFile){fprintf(logFile,"Vehicle controls: %s\n",ok?"attached":"unavailable (slot occupied)"); fflush(logFile);}
    }
    static bool triedTracks=false;
    if ((gradeWanted || dt10tracks::observerCount.load()) && !triedTracks) {
        triedTracks=true;
        bool ok=dt10tracks::install();
        if(logFile){fprintf(logFile,"Vehicle model / DT10 track renderer: %s\n",ok?"ready":"unavailable"); fflush(logFile);}
    }
    std::vector<Listing> work;
    {
        std::lock_guard guard(registryLock);
        for(auto& pair:listings) if(pair.second.pending || pair.second.trailer) work.push_back(pair.second);
    }
    for(const auto& row:work) {
        const char* status="applied";
        if(!registered(row.id.c_str(),row.trailer)) status="waiting for vehicle on the native board";
        else if(!row.pending) {
            // A site or catalogue reload can replace the offer table after the
            // board row was classified. Restore the missing listing on the next service.
            auto table=reinterpret_cast<Vector<Offer>*(*)()>(image+catalogueRva)();
            if(table && table->begin && table->end>=table->begin && table->end-table->begin<=1024 &&
               std::any_of(table->begin,table->end,[&](const Offer& offer){return matches(offer.id,row.id.c_str());}))continue;
            status="restoring trailer after catalogue reload";
        }
        else if(row.delivery && !addDelivery(row.id.c_str())) status="delivery unavailable or existing shipment differs";
        else {
            auto table=reinterpret_cast<Vector<Offer>*(*)()>(image+catalogueRva)();
            if(!mergeOffer(table,row,freeProfile())) status="catalogue unavailable";
        }
        std::lock_guard guard(registryLock);
        auto& current=listings.at(row.id);
        if(current.revision!=row.revision) continue;
        current.pending=strcmp(status,"applied")!=0;
        if(current.lastStatus!=status) {
            current.lastStatus=status;
            if(logFile){fprintf(logFile,"%s / %s: %s\n",row.owner.c_str(),row.id.c_str(),status); fflush(logFile);}
        }
    }
}
LRESULT CALLBACK onMessage(int code,WPARAM w,LPARAM l) {
    if(code==HC_ACTION && w==PM_REMOVE && !running) {
        dirtyvehicles::messageThread=GetCurrentThreadId();
        running=true;
        auto msg=reinterpret_cast<MSG*>(l);
        if((msg->message==WM_KEYDOWN || msg->message==WM_SYSKEYDOWN || msg->message==WM_KEYUP || msg->message==WM_SYSKEYUP)
           && msg->wParam==(UINT)menuKey()) {
            if((msg->message==WM_KEYDOWN || msg->message==WM_SYSKEYDOWN) && !(msg->lParam & (1L<<30))) openMenu();
            msg->message=WM_NULL;
        }
        auto wnd=GetForegroundWindow(); DWORD pid=0;
        if(wnd && GetWindowThreadProcessId(wnd,&pid) && pid==GetCurrentProcessId() && menuRequested.exchange(false)) showMenu(wnd);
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
    nativeReady=allocate && release && exactExecutable() && buildMatch();
    if(logFile){fprintf(logFile,"27267753 station and vehicle adapter: %s\n",nativeReady?"ready":"disabled"); fflush(logFile);}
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
    if(!identifier(owner)||!identifier(id)) return 0;
    std::lock_guard guard(registryLock);
    auto it=listings.find(id);
    if(it==listings.end() || it->second.owner!=owner) return 0;
    return it->second.pending ? 1 : 2;
}
void enableGrade() { gradeWanted=true; }
}
extern "C" __declspec(dllexport) int DirtyLib_RegisterTrailerOfferV1(const char* owner,const char* id,const char* text,float price) {
    return registerListing(owner,id,text,price,1,true);
}
extern "C" __declspec(dllexport) const DirtyApi* DirtyLib_GetAPI(uint32_t version) {
    static const DirtyApi api={sizeof(DirtyApi),1,registerOffer,setPrice,registerMenu,setting,saveSetting,openMenu,gradePanel,registerAxis,enableGrade,offerState};
    return version==1 ? &api : nullptr;
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        self=h; DisableThreadLibraryCalls(h);
        if(auto worker=CreateThread(nullptr,0,start,nullptr,0,nullptr)) CloseHandle(worker);
    }
    return TRUE;
}

