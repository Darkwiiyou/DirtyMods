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
void openMenu() {}
void activate(const MenuEntry& e) {
    int v=1;
    if(e.initial>=0) {
        v=!setting(e.owner.c_str(),e.key.c_str(),e.initial);
        if(!saveSetting(e.owner.c_str(),e.key.c_str(),v)) return;
    }
    e.action(v);
}

