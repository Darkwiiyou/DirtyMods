// Build as a console test with MSVC, /std:c++17 /EHsc /DNOMINMAX and user32.lib.
#include "../src/station.cpp"
#include <array>
#include <cassert>
int main() {
    alignas(16) std::array<char,0x16000> site{};
    alignas(16) char host[32]{};
    char local{}, other{};
    char label[]="dozer_dt10";
    GameString id{}; id.data=label; id.length=sizeof(label)-1;
    const char* machines[]={&other,&local};
    GameString* names[]={&id,&id};
    *reinterpret_cast<Vector<const char*>*>(site.data()+0x15750)={machines,machines+2,machines+2};
    *reinterpret_cast<Vector<GameString*>*>(site.data()+0x15768)={names,names+2,names+2};
    *reinterpret_cast<int*>(site.data()+0x15b3c)=1;
    *reinterpret_cast<char**>(host+0x10)=site.data()+0x49e0;
    GradeSensor manual{-1,false,false,1}, hold{-1,false,false,2};
    assert(!gradePanel(true));
    assert(gradeReading(host,&other,0,manual)==0 && !gradePanel(false));
    assert(gradeReading(host,&local,0,manual)==0 && gradePanel(true)==1);
    assert(gradeReading(host,&local,0,manual)==1);
    assert(gradeReading(host,&local,0,hold)==0 && gradePanel(false)==2);
    gradePulse.store(((GetTickCount64()-401)<<2)|2);
    assert(!gradePanel(true));
    puts("Grade panel: local seat filtering, manual/hold, one-shot click and stale state passed.");
}


