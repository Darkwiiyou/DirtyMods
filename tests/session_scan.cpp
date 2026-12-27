// A preview stack frame can resemble a live session up to the walker lookup.
#include <cassert>
#include <cstdio>
#include <vector>
#ifdef TEST_LIB
#include "../DirtyLib/shared/game.cpp"
#else
#include "../DirtyTools/source/src/game.cpp"
#ifdef TEST_DEC26
#include "../DirtyTools/source/src/staging_27700264.h"
#elif defined(TEST_STAGING5)
#include "../DirtyTools/source/src/staging_27678834.h"
#elif defined(TEST_DEC23)
#include "../DirtyTools/source/src/staging_27634278.h"
#elif defined(TEST_PREVIEW)
#include "../DirtyTools/source/src/staging_27601761.h"
#elif defined(TEST_COUNTED)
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
#elif defined(TEST_DEC26)
    return kStaging27700264;
#elif defined(TEST_STAGING5)
    return kStaging27678834;
#elif defined(TEST_DEC23)
    return kStaging27634278;
#elif defined(TEST_PREVIEW)
    return kStaging27601761;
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
#if defined(TEST_STAGING5) || defined(DIRTYLIB_27678834) || defined(TEST_DEC26) || defined(DIRTYLIB_27700264)
    constexpr bool staging5=true;
#else
    constexpr bool staging5=false;
#endif
#if defined(TEST_DEC26) || defined(DIRTYLIB_27700264)
    constexpr bool dec26=true;
#else
    constexpr bool dec26=false;
#endif
    uintptr_t weather[20]{};
    if (staging5) {
        field(dec26 ? 0x7c0 : 0x7a8)=uintptr_t(weather);
        assert(game::FieldAddress(s,b.weather+4)==uintptr_t(weather)+4);
        assert(game::FieldAddress(s,b.snow_thaw)==uintptr_t(weather)+0x78);
    }
    uintptr_t account[32]{}, rain[8]{}, trucks[12]{}, chains[3]{}, belt[2]{}, grade[34]{};
    if (b.rain) {
        field(dec26 ? 0xe018 : staging5 ? 0xdfd8 : 0xe058)=uintptr_t(account);
        field(dec26 ? 0x7d0 : staging5 ? 0x7b8 : 0x808)=uintptr_t(rain);
        field(dec26 ? 0x11a18 : staging5 ? 0x119d0 : 0x11a50)=uintptr_t(trucks);
        field(dec26 ? 0xdf60 : staging5 ? 0xdf20 : 0xdfa0)=uintptr_t(chains);
        field(dec26 ? 0xdfb0 : staging5 ? 0xdf70 : 0xdff0)=uintptr_t(belt);
        field(dec26 ? 0x910 : staging5 ? 0x8f0 : 0x950)=uintptr_t(grade);
    }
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
    // Exercise the exported reader on the same counted roster as Creative.
    // The word after the staging4 class pointer contains flags, not a length.
    g_session=s;
    if (b.rain) {
        assert(game::WriteDouble(b.balance,123.5));
        double balance=0;
        assert(game::ReadAt(uintptr_t(account)+0x68,balance) && balance==123.5);
        assert(game::FieldAddress(s,b.total_sales)==uintptr_t(account)+0xb8);
        assert(game::FieldAddress(s,b.recovery_paid)==uintptr_t(account)+0xc0);
        assert(game::FieldAddress(s,b.recovery_list)==uintptr_t(account)+0xd0);
        assert(game::FieldAddress(s,b.rain+4)==uintptr_t(rain)+4);
        assert(game::FieldAddress(s,b.loadout_trucks)==uintptr_t(trucks)+0x30);
        assert(game::FieldAddress(s,b.grade_sticks+7*32)==uintptr_t(grade)+8+7*32);
        assert(game::FieldAddress(s,b.body_chains)==uintptr_t(chains));
        assert(game::FieldAddress(s,b.body_belt)==uintptr_t(belt));
        field(dec26 ? 0xe018 : staging5 ? 0xdfd8 : 0xe058)=0;
        assert(!Sane(s) && !game::WriteDouble(b.balance,0));
        field(dec26 ? 0xe018 : staging5 ? 0xdfd8 : 0xe058)=3;
        assert(!Sane(s) && !game::ReadDouble(b.balance,balance));
        field(dec26 ? 0xe018 : staging5 ? 0xdfd8 : 0xe058)=uintptr_t(account);
        assert(Sane(s) && game::ReadDouble(b.balance,balance) && balance==123.5);
    }
#if defined(TEST_PREVIEW) || defined(DIRTYLIB_27601761) || defined(TEST_DEC23) || defined(DIRTYLIB_27634278) || defined(TEST_STAGING5) || defined(DIRTYLIB_27678834) || defined(TEST_DEC26) || defined(DIRTYLIB_27700264)
    assert(b.class_id_cstr);
#else
    assert(!b.class_id_cstr);
#endif
    struct Record { const char* id; size_t lengthOrFlags; };
    Record pipe{"pipe",b.class_id_cstr ? SIZE_MAX : 4};
    Record* classes[]{nullptr,&pipe};
    field(b.classes)=uintptr_t(classes);
    field(b.classes+8)=field(b.classes+16)=counted ? 2 : uintptr_t(classes+2);
    char id[5]{};
    assert(game::MachineClass(1,id,sizeof id) && !strcmp(id,"pipe"));
    assert(!game::MachineClass(0,id,sizeof id) && !game::MachineClass(2,id,sizeof id));
    assert(!game::MachineClass(1,id,4) && !game::MachineClass(1,id,0));
    field(b.classes+16)=counted ? 1 : uintptr_t(classes+1);
    assert(!game::MachineClass(1,id,sizeof id));
    g_session=0;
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