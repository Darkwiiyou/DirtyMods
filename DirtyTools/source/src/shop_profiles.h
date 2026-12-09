#pragma once
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace shop_profiles {
namespace fs = std::filesystem;
inline constexpr const wchar_t* files[] = {L"",L"expanded.toml",L"free.toml",L"expanded-free.toml"};
inline constexpr const wchar_t* labels[] = {L"Stock station",L"Add stock machines",L"Free stock catalogue",L"Add stock machines and make all offers free"};

inline bool contents(const fs::path& path, std::string& out) {
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if (!f) return false;
    auto n=f.tellg();
    if (n<=0 || n>65536) return false;
    out.resize(static_cast<size_t>(n));
    f.seekg(0);
    return bool(f.read(out.data(),n));
}
inline int selected(const fs::path& mod) {
    std::error_code ec;
    auto target=mod/L"override"/L"shop.toml";
    if (!fs::exists(target,ec)) return ec ? -1 : 0;
    std::string value;
    if (!contents(target,value)) return -1;
    for (int i=1;i<=3;++i) {
        std::string profile;
        if (contents(mod/L"catalogues"/files[i],profile) && profile==value) return i;
    }
    return -1;
}
inline bool freeAtStartup(const fs::path& mod) {
    const int mode=selected(mod);
    if (mode!=2 && mode!=3) return false;
    // The loader scans mod folders in sorted order. Respect a later shop provider.
    std::error_code ec;
    for (fs::directory_iterator it(mod.parent_path(),ec),end; !ec && it!=end; it.increment(ec)) {
        if (it->path()>mod && it->is_directory(ec) && fs::exists(it->path()/L"override"/L"shop.toml",ec))
            return false;
    }
    return !ec;
}
inline const wchar_t* apply(const fs::path& mod,int choice) {
    if (choice<0 || choice>3) return L"Select a catalogue.";
    std::error_code ec;
    auto dst=mod/L"override"/L"shop.toml";
    auto active=selected(mod);
    if (active<0) return L"Existing shop.toml differs from the supplied profiles. Left untouched.";
    if (active==choice) return L"This catalogue is already selected.";
    if (choice==0)
        return DeleteFileW(dst.c_str()) ? L"Stock catalogue selected. Restart Dirt Town." : L"Could not remove the shop override.";

    for (fs::directory_iterator it(mod.parent_path(),ec),end; !ec && it!=end; it.increment(ec)) {
        if (it->path()==mod) continue;
        if (fs::is_directory(it->path(),ec) && fs::exists(it->path()/L"override"/L"shop.toml",ec))
            return L"Another mod provides shop.toml. Resolve that conflict first.";
        if (ec) break;
    }
    if (ec) return L"Could not check the other installed mods.";
    fs::create_directories(dst.parent_path(),ec);
    if (ec) return L"Could not create the shop override folder.";
    auto src=mod/L"catalogues"/files[choice];
    std::string data;
    if (!contents(src,data)) return L"Shop catalogue missing. Install the complete DirtyTools package.";
    auto tmp=mod/(L"shop-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".tmp");
    if (!CopyFileW(src.c_str(),tmp.c_str(),TRUE)) return L"Could not stage shop.toml.";
    bool success=MoveFileExW(tmp.c_str(),dst.c_str(),MOVEFILE_WRITE_THROUGH|(active?MOVEFILE_REPLACE_EXISTING:0))!=FALSE;
    if (!success) DeleteFileW(tmp.c_str());
    return success ? L"Catalogue saved. Restart Dirt Town to use it." : L"Could not commit the shop override.";
}
}
