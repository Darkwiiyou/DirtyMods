// A preview stack frame can resemble a live session up to the walker lookup.
#include <cassert>
#include <cstdio>
#include <vector>
#ifdef TEST_LIB
#define DIRTYLIB_27489676
#include "../DirtyLib/shared/game.cpp"
#else
#include "../DirtyTools/source/src/game.cpp"
#include "../DirtyTools/source/src/staging_27489676.h"
#endif
void Log(const char*, ...) {}
namespace game {
 const Build& B(){
#ifdef TEST_LIB
    return staging3::profile;
#else
    return kStaging27489676;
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
    int crew[1]{};
    field(b.crew_pay)=uintptr_t(crew);
    field(b.crew_pay+8)=field(b.crew_pay+16)=uintptr_t(crew+1);
    field(b.walker_base)=1;
    auto list=[&](uintptr_t at){field(b.machines)=at;field(b.machines+8)=field(b.machines+16)=at+16;};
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
    field(b.machines+16)=uintptr_t(slots+1);
    assert(!Sane(s));
    list(uintptr_t(slots));
    walker[1]=uintptr_t("dozer00");
    assert(!Sane(s));
    VirtualFree(missing,0,MEM_RELEASE);
    RemoveVectoredExceptionHandler(guard);
    printf("Menu, inaccessible list, walker, name and valid player: %ld access violations\n",trips);
    return trips ? 1 : 0;
}