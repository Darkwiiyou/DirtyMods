#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>

// Optional isolated-game fixture for build 27267753. The release installer never installs it.
namespace {
struct Span {char* first; char* end; char* limit;};
struct Pose {float axis[4][4]; double position[4];};
struct Board {char* rows; size_t count;};
enum Kind {Fixed,Shoe,Wheel};
struct Part {Kind kind;int side;double phaseOrRadius,z,y;};
struct PathPoint {double distance,z,y;};
#include "../src/dt10_rig.inc"
template<class T> T& field(char* ptr,int offset) {return *reinterpret_cast<T*>(ptr+offset);}

bool exercise(uintptr_t exe,char* definition,FILE* log) {
    auto res=field<char*>(definition,0xa30);
    if (!res) return false;
    auto prim=field<Span>(res,0x18),spec=field<Span>(definition,0x20);
    if (prim.end-prim.first!=primitiveCount*44 || spec.end-spec.first!=4*0x130) return false;
    int expectedMass[]={60856,3400,2800,3200};
    for (int i=0;i<4;++i) {
        float mass=field<float>(spec.first+0x130*i,0x20);
        fprintf(log,"Parsed body %d: %.1f kg\n",i,mass);
        if (mass!=expectedMass[i]) return false;
    }
    alignas(32) static char machine[0x3000]{}, bodies[4*128]{}, vm[0x300]{};
    field<uintptr_t>(machine,0)=exe+0x1d7d1e0;
    field<char*>(machine,0x588)=res;
    field<char*>(machine,0x1048)=definition;
    field<int>(machine,0x102c)=17;
    field<char*>(machine,0x1058)=bodies;
    field<char*>(machine,0x1060)=bodies+sizeof bodies;
    field<char*>(machine,0x10e0)=vm;
    for (int i=0;i<4;++i)
        for (int k=0;k<3;++k) field<Pose>(bodies+128*i,32).axis[k][k]=1;
    using Render=uintptr_t(*)(char*,Span*,bool);
    auto draw=*reinterpret_cast<Render*>(exe+0x1d7d368);
    if (reinterpret_cast<uintptr_t>(draw)==exe+0x1ad7e0) return false;

    alignas(32) static char record[2][0x120*1200]{};
    const float speeds[][2]={{0,0},{1,-1},{-1,1},{1,1},{-1,-1},{1,0},{-1,0}};
    const int expectedMoved[]={0,116,0,116,0,58,0};
    for (int t=0;t<7;++t) {
        field<double>(vm,0x38)=.25*t;
        field<float>(machine,0x10c4)=speeds[t][0];
        field<float>(machine,0x10c8)=speeds[t][1];
        auto buffer=record[t!=0];
        Span list{buffer,buffer,buffer+sizeof record[0]};
        draw(machine,&list,false);
        bool moved[sizeof(parts)/sizeof(*parts)]{};
        int used=0;
        for(char* row=list.first;row!=list.end;row+=0x120) {
            if(field<int>(row,0x6c)!=3 || field<uint16_t>(row,0x78)!=17) continue;
            ++used;
            int index=field<uint16_t>(row,0x7a);
            if (index>=primitiveCount) return false;
            int node=field<int>(prim.first+44*index,0);
            if (node<0 || node>=int(sizeof(parts)/sizeof(*parts))) return false;
            auto& p=parts[node];
            auto& rest=field<Pose>(record[0]+(row-list.first),0);
            auto& current=field<Pose>(row,0);
            if (p.kind!=Fixed && (fabs(rest.position[0]-(p.side==0?1.275:-1.275))>1e-4 ||
                fabs(rest.position[1]-p.y)>1e-4 || fabs(rest.position[2]-p.z)>1e-4)) {
                fprintf(log,"Node %d rest got (%f,%f,%f) expected (%f,%f,%f)\n",node,rest.position[0],rest.position[1],rest.position[2],p.side==0?1.275:-1.275,p.y,p.z);
                return false;
            }
            double diff=0;
            for (int k=0;k<3;++k) {
                diff+=fabs(rest.position[k]-current.position[k]);
                for (int j=0;j<3;++j) diff+=fabs(rest.axis[k][j]-current.axis[k][j]);
            }
            if (diff>1e-4) {
                if (p.kind==Fixed || (t==5 && p.side==1)) return false;
                moved[node]=true;
            }
        }
        int n=0;for(bool v:moved) n+=v;
        fprintf(log,"Native draw %d: %d draws, %d moving nodes\n",t,used,n);
        if (used!=primitiveCount || n!=expectedMoved[t]) return false;
    }
    return true;
}

bool check(uintptr_t exe,FILE* log) {
    // The installer has already enforced the game SHA. Also verify this fixture's
    // registry entry before using its exact-build layouts.
    if (memcmp(reinterpret_cast<void*>(exe+0x3afcc0),"\x41\x57\x41\x56\x57\x56\x53",7)) return false;
    Board board{};
    reinterpret_cast<Board*(*)(Board*)>(exe+0x48bb10)(&board);
    bool stock=false,custom=false;
    for(size_t i=0;i<board.count;++i) {
        auto name=field<char*>(board.rows+i*32,0);
        stock|=strcmp(name,"dozer")==0;
        custom|=strcmp(name,"dozer_dt10")==0;
    }
    if (!stock || !custom) return false;
    fprintf(log,"Native board accepted dozer and dozer_dt10\n");
    WNDCLASSW c{};
    c.lpfnWndProc=DefWindowProcW;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"SDL_app";
    RegisterClassW(&c);
    HWND window=CreateWindowExW(0,L"SDL_app",L"Dirt Town DT10 fixture",WS_OVERLAPPEDWINDOW,0,0,1,1,nullptr,nullptr,c.hInstance,nullptr);
    for(int i=0;i<150 && *reinterpret_cast<uintptr_t*>(exe+0x1d7d368)==exe+0x1ad7e0;++i) {
        PostMessageW(window,WM_NULL,0,0);
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        Sleep(20);
    }
    auto registry=reinterpret_cast<char*(*)()>(exe+0x3afcc0)();
    auto items=field<Span>(registry,0x18);
    for(char* row=items.first;row!=items.end;row+=112)
        if (!strcmp(field<char*>(row,0),"dozer_dt10")) return exercise(exe,field<char*>(row,96),log);
    return false;
}
DWORD WINAPI run(void*) {
    Sleep(160);
    FILE* log=fopen("dt10-render-test.txt","w");
    if (!log) return 1;
    bool passed=false;
    __try { passed=check(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),log); }
    __except(EXCEPTION_EXECUTE_HANDLER) {fprintf(log,"Native fixture error %lx\n",GetExceptionCode());}
    fprintf(log,"%s\n",passed?"PASS":"FAIL");
    fclose(log);
    return 0;
}
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,void*) {
    if (reason==DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        if(auto thread=CreateThread(nullptr,0,run,nullptr,0,nullptr)) CloseHandle(thread);
    }
    return TRUE;
}
