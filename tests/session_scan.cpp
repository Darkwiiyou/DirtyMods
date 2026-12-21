// A preview stack frame can resemble a live session up to the walker lookup.
#include <cassert>
#include <cstdio>
#include <vector>
#ifdef TEST_LIB
#include "../DirtyLib/shared/game.cpp"
#else
#include "../DirtyTools/source/src/game.cpp"
#ifdef TEST_COUNTED
#include "../DirtyTools/source/src/staging_27535554.h"
#else
#include "../DirtyTools/source/src/staging_27427751.h"
#endif
#endif
void Log(const char*, ...) {}
namespace game {
 const Build& B(){
#ifdef TEST_LIB
    return staging3::profile;
#elif defined(TEST_COUNTED)
    return kStaging27535554;
#else
    return kStaging27427751;
#endif
 }
 bool Known(){return true;}
 const char* BuildName(){return "test";}
 uintptr_t Fn(const Code&){return 0;}
}
static LONG trips;
static LONG CALLBACK observe(EXCEPTION_POINTERS* info){
    if(info->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION) InterlockedIncrement(&trips);
    return EXCEPTION_CONTINUE_SEARCH;
}
int main(){
    auto guard=AddVectoredExceptionHandler(1,observe);
    assert(guard);
    std::vector<uint8_t> bytes(0x30000);
    auto s=reinterpret_cast<uintptr_t>(bytes.data());
    auto& b=game::B();
    auto field=[&](uintptr_t offset)->uintptr_t&{return *reinterpret_cast<uintptr_t*>(s+offset);};
#ifdef TEST_COUNTED
    constexpr bool counted = true;
    assert(b.counted_arrays);
    uintptr_t end = 2, cap = 3;
    assert(game::ArrayBounds(true, 0x1000, end, cap, 24) && end == 0x1030 && cap == 0x1048);
    end = 1;
    assert(!game::ArrayEnd(true, 0, end, 8));
    assert(!game::ArrayEnd(true, UINTPTR_MAX-3, end, 8));
#else
    constexpr bool counted = false;
#endif
#ifndef TEST_LIB
    for (size_t stride : {0x2e0, 4, 1024*32}) {
        uintptr_t rows[]{0x100000, counted ? 2 : 0x100000+2*stride, counted ? 3 : 0x100000+3*stride};
        size_t n;
        assert(game::ArraySize(counted,rows,stride,3,n) && n==2);
        assert(!game::ArraySize(counted,rows,stride,1,n));
        rows[1] -= counted ? 1 : stride;
        assert(game::ArraySize(counted,rows,stride,3,n) && n==1);
        rows[2] = 0;
        assert(!game::ArraySize(counted,rows,stride,3,n));
    }
#endif
    int crew[1]{};
    field(b.crew_pay)=uintptr_t(crew);
    field(b.crew_pay+8)=field(b.crew_pay+16)=counted ? 1 : uintptr_t(crew+1);
    field(b.walker_base)=1;
    auto list=[&](uintptr_t at){field(b.machines)=at;field(b.machines+8)=field(b.machines+16)=counted ? 2 : at+16;};
    list(0xe6e78);
    assert(!Sane(s));
    printf("Captured menu candidate, slot 1 at 0xe6e80: %ld access violations\n",trips);
    void* missing=VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_NOACCESS);
    assert(missing);
    list(uintptr_t(missing));
    assert(!Sane(s));
    uintptr_t slots[2]{0,uintptr_t(missing)};
    list(uintptr_t(slots));
    assert(!Sane(s));
    uintptr_t walker[5]{0,uintptr_t(missing),7};
    slots[1]=uintptr_t(walker);
    assert(!Sane(s));
    walker[1]=uintptr_t("walker0");
    assert(Sane(s));
    field(b.machines+16)=counted ? 1 : uintptr_t(slots+1);
    assert(!Sane(s));
    list(uintptr_t(slots));
    walker[1]=uintptr_t("dozer00");
    assert(!Sane(s));
    VirtualFree(missing,0,MEM_RELEASE);
    RemoveVectoredExceptionHandler(guard);
    printf("Menu, inaccessible list, walker, name and valid player: %ld access violations\n",trips);
    return trips ? 1 : 0;
}