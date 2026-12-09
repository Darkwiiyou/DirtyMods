std::filesystem::path settingsFile() {
    wchar_t path[32768]{};
    if(!GetModuleFileNameW(self,path,32768)) return {};
    return std::filesystem::path(path).parent_path()/L"DirtyLib.ini";
}
std::wstring wide(const char* utf8) {
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8,-1,nullptr,0);
    if(n<=0) return {};
    std::wstring s(n,L'\0'); MultiByteToWideChar(CP_UTF8,0,utf8,-1,s.data(),n); s.pop_back(); return s;
}
int setting(const char* owner,const char* key,int fallback) {
    if(!identifier(owner)||!identifier(key)) return fallback;
    return GetPrivateProfileIntW(wide(owner).c_str(),wide(key).c_str(),fallback,settingsFile().c_str());
}
int saveSetting(const char* owner,const char* key,int value) {
    if(!identifier(owner)||!identifier(key)) return 0;
    return WritePrivateProfileStringW(wide(owner).c_str(),wide(key).c_str(),std::to_wstring(value).c_str(),settingsFile().c_str());
}
std::atomic<bool> menuRequested{false};
void openMenu() {menuRequested=true;}
void activate(const MenuEntry& e) {
    int v=1;
    if(e.initial>=0) {
        v=!setting(e.owner.c_str(),e.key.c_str(),e.initial);
        if(!saveSetting(e.owner.c_str(),e.key.c_str(),v)) return;
    }
    e.action(v);
}
int& menuKey() {
    static int key=setting("DirtyLib","MenuVK",VK_F10);
    return key;
}
void showMenu(HWND wnd) {
    std::vector<MenuEntry> entries;
    {std::lock_guard guard(registryLock); for(auto& pair:menus) entries.push_back(pair.second);}
    HMENU popup=CreatePopupMenu();
    if(!popup) return;
    AppendMenuW(popup,MF_STRING|MF_DISABLED,0,L"DirtyLib mod settings");
    for(size_t i=0;i<entries.size();++i) {
        auto& e=entries[i];
        bool checked=e.initial>=0 && setting(e.owner.c_str(),e.key.c_str(),e.initial);
        auto title=wide((e.owner+"  /  "+e.label).c_str());
        AppendMenuW(popup,MF_STRING|(checked?MF_CHECKED:0),i+1,title.c_str());
    }
    const int choices[]={VK_F2,VK_F9,VK_F10,VK_F11};
    const wchar_t* labels[]={L"F2",L"F9",L"F10",L"F11"};
    HMENU keys=CreatePopupMenu();
    if(keys) {
        for(unsigned i=0;i<4;i++)
            AppendMenuW(keys,MF_STRING|(choices[i]==menuKey()?MF_CHECKED:0),entries.size()+1+i,labels[i]);
        if(!AppendMenuW(popup,MF_POPUP,reinterpret_cast<UINT_PTR>(keys),L"Mod menu key")) DestroyMenu(keys);
    }
    POINT point{}; GetCursorPos(&point);
    UINT selected=TrackPopupMenuEx(popup,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,point.x,point.y,wnd,nullptr);
    DestroyMenu(popup);
    if(!selected) return;
    if(selected>entries.size()) {
        auto index=selected-entries.size()-1;
        if(index<4 && saveSetting("DirtyLib","MenuVK",choices[index])) menuKey()=choices[index];
        return;
    }
    auto& e=entries[selected-1];
    activate(e);
}

