// Disposable 27290801 and 27314317 native assembly check for the format-2 work machines.
// The caller owns the imported registry and runs this before unloading the site.
#pragma once
struct alignas(32) FactoryPose { float axes[4][4]{}; double position[4]{}; };
static bool driveYard(uintptr_t base,char* machine,void* world,char* root,std::ofstream& log,bool latest,bool loader=false) {
    // A loaded site supplies the per-machine notification sink. The bench has no audio/UI owner.
    *reinterpret_cast<uintptr_t*>(machine+(latest?0xd68:0xd58))=1;
    *reinterpret_cast<void(**)(void*,const int*,const float*)>(machine+(latest?0xd70:0xd60))=+[](void*,const int*,const float*){};
    auto table=*reinterpret_cast<uintptr_t**>(machine);
    if(table[3]!=base+(latest?0x1ca4c0:0x1c5e20) || table[4]!=base+(latest?0x1b8830:0x1b5060))return false;
    auto physics=reinterpret_cast<void(*)(char*,void*,float,void*)>(table[3]);
    auto sync=reinterpret_cast<void(*)(char*,void*)>(table[4]);
    auto advance=reinterpret_cast<void(*)(void*,float)>(base+(latest?0x409220:0x3fa720));
    alignas(32) char input[512]{};
    float* levers=reinterpret_cast<float*>(input+0x50);
    auto pos=reinterpret_cast<double*>(root+0x60);
    auto run=[&](int ticks,float pedal,float brake){
        levers[0]=pedal;
        levers[2]=brake;
        for(int tick=0;tick<ticks;++tick){
            machine[(latest?0xca4:0xc90)]=2;machine[(latest?0xca5:0xc91)]=1;
            *reinterpret_cast<float*>(input+0x3c)=std::abs(pedal);
            physics(machine,world,1.f/60,input);
            advance(world,1.f/60);
            sync(machine,world);
        }
        log<<"Pedal "<<pedal<<" brake "<<brake<<" position "<<pos[0]<<" "<<pos[1]<<" "<<pos[2]<<std::endl;
        return pos[2];
    };
    log<<"Starting native cab and world steps"<<std::endl;
    auto start=run(120,0,1);
    auto axis=[&](int i,int j){ return reinterpret_cast<const float*>(root+i*224+0x20+j*16); };
    auto dot=[](const float* a,const float* b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
    auto pitch=[&](int i,int parent){
        return std::atan2(dot(axis(i,2),axis(parent,1)),dot(axis(i,2),axis(parent,2)));
    };
    auto yaw=[&](int i){
        return std::atan2(dot(axis(i,2),axis(0,0)),dot(axis(i,2),axis(0,2)));
    };
    if(!loader && latest){
        auto slide=[&](int i,int parent){
            auto p=reinterpret_cast<const double*>(root+i*224+0x60);
            auto q=reinterpret_cast<const double*>(root+parent*224+0x60);
            auto up=axis(parent,1);
            return (p[0]-q[0])*up[0]+(p[1]-q[1])*up[1]+(p[2]-q[2])*up[2];
        };
        auto measure=[&](int ticks){
            run(ticks,0,1);
            log<<"DA receiver "<<yaw(1)<<" apron "<<pitch(8,1)<<" intake "<<slide(9,8)
               <<" surge "<<slide(10,0)<<" diverter "<<pitch(11,0)<<std::endl;
        };
        measure(780);
        // Center of the lower edge of the 3.82 m DA push board in its own frame.
        const auto board=reinterpret_cast<const double*>(root+25*224+0x60);
        const double gap=board[1]-.76*axis(25,1)[1]+5.36*axis(25,2)[1];
        log<<"DA push-board clearance "<<gap<<" m"<<std::endl;
        if(!(pitch(8,1)<-1.2))return false;
        levers[6]=1;measure(840);
        if(!(std::abs(pitch(8,1))<.03))return false;
        levers[3]=levers[7]=levers[8]=1;measure(180);
        if(!(std::abs(slide(9,8))<.01 && slide(10,0)>.35))return false;
        measure(240);
        if(!(slide(9,8)>.32 && pitch(11,0)>1.15))return false;
        levers[11]=1;measure(100);levers[11]=0;measure(180);
        if(!(yaw(1)>.35 && yaw(1)<.45))return false;
        levers[12]=1;measure(220);levers[12]=0;measure(180);
        if(!(yaw(1)<-.4 && yaw(1)>-.55))return false;
        levers[6]=0;measure(60);
        if(!(std::abs(pitch(8,1))<.03))return false;
        measure(1080);
        if(!(pitch(8,1)<-1.2 && std::abs(yaw(1))<.02 && std::abs(slide(9,8))<.01 &&
             std::abs(slide(10,0))<.01 && std::abs(pitch(11,0))<.03))return false;
        start=pos[2];
    }
    const int travelTicks=240;
    if(loader){
        auto boom=[&]{return pitch(2,1);};
        auto bucket=[&]{return pitch(3,1);};
        levers[3]=1;run(120,0,1);
        const float raised=boom(), level=bucket();
        levers[3]=0;levers[4]=-1;run(100,0,1);
        const float dumped=bucket();
        log<<"XL lift "<<raised<<" level "<<level<<" dumped "<<dumped<<std::endl;
        if(!(raised>.6f && std::abs(level)<.05f && dumped<-.6f && std::abs(boom()-raised)<.05f))return false;
        levers[4]=1;run(100,0,1);
        if(!(std::abs(bucket())<.05f))return false;
        levers[4]=0;levers[3]=-1;run(180,0,1);
        levers[3]=0;run(60,0,1);
        auto bpos=reinterpret_cast<const double*>(root+3*224+0x60);
        auto edge=bpos[1]+axis(3,1)[1]*.77290315+axis(3,2)[1]*7.73078095;
        log<<"XL lowered boom "<<boom()<<" bucket "<<bucket()<<" tooth clearance "<<edge<<std::endl;
        if(!(boom()<-.19 && std::abs(bucket())<.05 && std::abs(edge)<.03))return false;
        levers[3]=1;run(35,0,1);levers[3]=0;run(45,0,1);
        start=pos[2];
    }
    auto forward=run(travelTicks,1,0);
    auto stop=run(120,0,1);
    auto held=run(60,0,1);
    auto reverse=run(travelTicks,-1,0);
    log<<"Drive distances "<<forward-start<<" stop "<<stop-forward<<" drift "<<held-stop<<" reverse "<<held-reverse<<std::endl;
    if(forward-start<5 || std::abs(stop-forward)>(loader?5:2) || std::abs(held-stop)>.05 || held-reverse<5)return false;
    // The body basis comes from the solver after synchronizing the machine.
    auto heading=[&]{
        auto forwardAxis=reinterpret_cast<float*>(root+0x40);
        return std::atan2(forwardAxis[0],forwardAxis[2]);
    };
    auto turn=[&](float steer){
        levers[1]=0;
        run(180,0,1);
        levers[1]=steer;
        run(180,.75f,0);
        auto previous=heading();
        double turnAngle=0.;
        for(int sample=0;sample<6;++sample){
            run(60,.75f,0);
            auto angle=heading();
            turnAngle+=std::atan2(std::sin(angle-previous),std::cos(angle-previous));
            previous=angle;
        }
        log<<"Steer "<<steer<<" sustained yaw (rad) "<<turnAngle<<std::endl;
        if(loader){
            const auto bend=yaw(1);
            log<<"XL frame bend "<<bend<<" rad"<<std::endl;
            if(!(bend*steer<-.1 && std::abs(bend)<.58))return 0.;
        }
        return turnAngle;
    };
    auto firstTurn=turn(.65f);
    auto secondTurn=turn(-.65f);
    if(loader)return firstTurn<-.05 && secondTurn>.05;
    return firstTurn>.05 && secondTurn<-.05;
}
static bool checkFactory(uintptr_t base,char* row,int count,std::ofstream& log,bool latest,bool loaderRevision=false) {
    alignas(32) static char world[0x4000]{};
    static bool initialized=false;
    if(!initialized){
        reinterpret_cast<void(*)(void*)>(base+(latest?0x41cb00:0x40e000))(world);
        alignas(32) double center[4]={0,-1,0,0};
        alignas(16) float half[4]={100,1,100,0};
        reinterpret_cast<unsigned(*)(void*,double*,float*)>(base+(latest?0x4130f0:0x4045f0))(world,center,half);
        initialized=true;
    }
    static char* machines[6]{};
    static Vec roster{reinterpret_cast<char*>(machines),reinterpret_cast<char*>(machines),
                      reinterpret_cast<char*>(machines+6)};
    auto make=reinterpret_cast<char*(*)(Vec*)>(base+(latest?0x19ca940:0x19ba240));
    auto assign=reinterpret_cast<void(*)(String*,const String*)>(base+(latest?0x1b61430:0x1b4fa70));
    auto build=reinterpret_cast<void(*)(void*,void*,const void*,FactoryPose*,float*)>(base+(latest?0x1cc760:0x1c8000));
    auto id=*reinterpret_cast<char**>(row);
    for(unsigned i=0;i<2;++i){
        auto m=make(&roster);
        if(!m || *reinterpret_cast<uintptr_t*>(m)!=base+(latest?0x1dd2b20:0x1dc18c0))return false;
        assign(reinterpret_cast<String*>(m+(latest?0x1b20:0x17f0)),reinterpret_cast<String*>(row+32));
        assign(reinterpret_cast<String*>(m+(latest?0x1b40:0x1810)),reinterpret_cast<String*>(row));
        uintptr_t shared[]={*reinterpret_cast<uintptr_t*>(row+96),0};
        FactoryPose pose{};
        for(int axis=0;axis<3;++axis)pose.axes[axis][axis]=1;
        // The loader turns through a 40 m arc. Keep its lane clear of parked peers.
        pose.position[0]=(loaderRevision || !strcmp(id,"xl_loader")) ? 64.+i*14. : !strcmp(id,"da612c") ? -64.+i*26. : -16.+i*13.;
        pose.position[1]=1.05;
        alignas(16) float rotation[4]={0,0,0,1};
        log<<"Building "<<id<<" instance "<<i+1<<std::endl;
        try { build(m,world,shared,&pose,rotation); }
        catch(const std::exception& error){ log<<id<<" assembly: "<<error.what()<<std::endl;return false; }
        auto bodies=reinterpret_cast<Vec*>(m+(latest?0x1078:0x1058));
        if(!bodies->begin || bodies->end-bodies->begin!=224*count)return false;
        if(latest && loaderRevision){
            // XL R2 and Yard R3/R4 register the two articulated halves only.
            auto hulls=reinterpret_cast<Vec*>(m+0x658);
            if(!hulls->begin || hulls->end-hulls->begin!=8)return false;
            for(int j=0;j<2;++j)
                if(reinterpret_cast<unsigned*>(hulls->begin)[j]!=
                   *reinterpret_cast<unsigned*>(bodies->begin+224*j))return false;
            log<<"Verified both chassis hulls on "<<id<<std::endl;
        }
        static std::set<unsigned> owners;
        for(int body=0;body<count;++body){
            unsigned bodyId=*reinterpret_cast<unsigned*>(bodies->begin+224*body);
            if(bodyId==UINT_MAX || !owners.insert(bodyId).second)return false;
        }
        if(!strcmp(id,"da612c")){
            auto wheels=reinterpret_cast<Vec*>(m+(latest?0xf18:0xef8));
            if(!wheels->begin||wheels->end-wheels->begin!=8*0x1a0)return false;
            constexpr int wheelBody[]={0,0,13,15,0,0,12,14};
            for(int j=0;j<8;++j){
                auto owner=*reinterpret_cast<unsigned*>(wheels->begin+j*0x1a0);
                if(owner!=*reinterpret_cast<unsigned*>(bodies->begin+224*wheelBody[j])){
                    log<<"Wrong contact owner at wheel "<<j<<std::endl;return false;
                }
            }
            auto definition=*reinterpret_cast<char**>(row+96);
            if(std::abs(*reinterpret_cast<float*>(definition+0x84)-.59f)>.001f ||
               std::abs(*reinterpret_cast<float*>(definition+0x9c)-2.35f)>.001f)return false;
            log<<"Eight wheel owners verified for "<<id<<" instance "<<i+1<<std::endl;
        }
        if((loaderRevision || !strcmp(id,"xl_loader"))){
            auto wheels=reinterpret_cast<Vec*>(m+0xf18);
            if(!wheels->begin || wheels->end-wheels->begin!=4*0x1a0)return false;
            for(int j=0;j<4;++j)
                if(*reinterpret_cast<unsigned*>(wheels->begin+j*0x1a0)!=*reinterpret_cast<unsigned*>(bodies->begin+(j/2)*224))return false;
            log<<"Two wheel contacts per frame verified for "<<id<<" instance "<<i+1<<std::endl;
            if(i==0&&!driveYard(base,m,world,bodies->begin,log,latest,true))return false;
        }
        if(!strcmp(id,"da612c") && i==0 && !driveYard(base,m,world,bodies->begin,log,latest))return false;
        log<<"Assembled "<<id<<" bodies "<<count<<" root "<<*reinterpret_cast<unsigned*>(bodies->begin)<<std::endl;
    }
    return true;
}
