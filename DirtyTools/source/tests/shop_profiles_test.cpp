#include "../src/shop_profiles.h"
#include <cassert>
#include <cstdio>

int wmain(int argc,wchar_t** argv) {
    if(argc!=3) return 2;
    namespace fs=std::filesystem;
    const fs::path mod=fs::path(argv[2])/L"mods"/L"DirtyTools";
    if(fs::exists(mod)) return 2;
    fs::create_directories(mod);
    fs::copy(argv[1],mod/L"catalogues",fs::copy_options::recursive);
    using namespace shop_profiles;
    assert(selected(mod)==0);
    for(int mode:{1,2,3,1,0}){
        apply(mod,mode);
        assert(selected(mod)==mode);
        assert(freeAtStartup(mod)==(mode==2 || mode==3));
        if (mode==2 || mode==3) {
            std::string text;
            assert(contents(mod/L"override"/L"shop.toml",text));
            assert(text.find("price = 0.0")==std::string::npos);
        }
    }
    auto other=mod.parent_path()/L"Other"/L"override";
    fs::create_directories(other);
    std::ofstream(other/L"shop.toml")<<"# another catalogue";
    apply(mod,1);
    assert(selected(mod)==0);
    fs::remove(other/L"shop.toml");
    apply(mod,3);
    std::ofstream(other/L"shop.toml")<<"# wins by loader order";
    assert(!freeAtStartup(mod));
    fs::remove(other/L"shop.toml");
    std::ofstream(mod/L"override"/L"shop.toml")<<"# custom";
    assert(selected(mod)==-1);
    apply(mod,3);apply(mod,0);
    std::string kept;
    assert(contents(mod/L"override"/L"shop.toml",kept) && kept=="# custom");
    std::puts("Four station modes, stock restoration, competing provider and foreign catalogue preservation passed.");
}
