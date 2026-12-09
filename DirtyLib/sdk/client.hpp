#pragma once
#include <windows.h>
#include <filesystem>
#include "dirtylib.h"
inline const DirtyApi* dirtyLib() {
    static const DirtyApi* api=[]()->const DirtyApi* {
        wchar_t exe[32768];
        auto n=GetModuleFileNameW(nullptr,exe,32768);
        if (!n || n>=32768) return nullptr;
        auto dll=std::filesystem::path(exe).parent_path()/L"mods"/L"DirtyLib"/L"DirtyLib.dll";
        HMODULE lib=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        auto get=lib ? reinterpret_cast<DirtyGetApi>(GetProcAddress(lib,"DirtyLib_GetAPI")) : nullptr;
        auto v=get ? get(1) : nullptr;
        return v && v->version==1 && v->size>=sizeof(DirtyApi) ? v : nullptr;
    }();
    return api;
}

