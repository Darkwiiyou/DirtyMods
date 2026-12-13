#include "../src/station.cpp"
#include <cassert>
#include <thread>
#include <limits>

int main(){
    auto api=DirtyLib_GetSimulationAPI(1);
    assert(api && api->size==sizeof(*api) && api->version==1);
    assert(!DirtyLib_GetSimulationAPI(0) && !DirtyLib_GetSimulationAPI(2));
    DirtySimSpec s{sizeof(s),DSIM_PROFILE,DSIM_PROFILE_BODIES,"Lab","lab_rover","Rover",1200,nullptr};
    DirtySimPlan p{sizeof(p)};
    assert(api->plan(&s,&p)==DSIM_UNAVAILABLE);
    runtimeadapter::initialized=true;
    stationLayout=&station90801;
    assert(api->publish(&s)==DSIM_UNSUPPORTED);
    stationLayout=&station14317;
    dirtyvehicles::staging=true;
    DirtySimPlan small{};
    assert(api->plan(&s,&small)==DSIM_INVALID);
    assert(api->plan(nullptr,&p)==DSIM_INVALID);
    s.size=sizeof(s)-1;assert(api->publish(&s)==DSIM_INVALID);s.size=sizeof(s);
    assert(api->plan(&s,&p)==DSIM_OK && !p.missing && !*p.family && p.build==27314317);
    for(auto f:{DSIM_SOLVER_STEP,DSIM_CONTACT_IMPULSES,DSIM_INDEPENDENT_CHASSIS,DSIM_FAMILY_PHYSICS}){
        s.required=f;
        assert(api->plan(&s,&p)==DSIM_UNSUPPORTED && p.missing==unsigned(f));
        assert(api->publish(&s)==DSIM_UNSUPPORTED);
    }
    assert(!listings.count(s.item));
    s.required=DSIM_FAMILY_PHYSICS;
    for(auto b:{DSIM_HOOKLIFT,DSIM_DOZER,DSIM_HAULER,DSIM_COMPACTOR,DSIM_LARGE_LOADER}){
        s.backend=b;
        assert(api->plan(&s,&p)==DSIM_OK && p.family[0] && !(p.supported&DSIM_PROFILE_BODIES));
        assert(api->publish(&s)==DSIM_SPEC_MISSING && !listings.count(s.item));
    }
    s.item="too_long_for_loader"; assert(api->plan(&s,&p)==DSIM_INVALID);
    s.backend=DSIM_PROFILE;s.required=DSIM_OBSERVED_MOTION;
    for(auto item:{"hooklift","DOZER","large_loader","truck","walker","tipper"})
        {s.item=item;assert(api->publish(&s)==DSIM_COLLISION);}
    for(auto item:{"..","../mod","a/b","bad:mod","."})
        {s.item=item;assert(api->publish(&s)==DSIM_INVALID);}
    s.item="lab_rover";s.carried="tipper";assert(api->publish(&s)==DSIM_INVALID);
    s.carried=nullptr;s.price=std::numeric_limits<float>::quiet_NaN();
    assert(api->publish(&s)==DSIM_INVALID);s.price=1200;
    assert(api->publish(&s)==DSIM_OK && offerState(s.owner,s.item)==1);
    assert(setPrice("Lab","lab_rover",3000));
    assert(api->publish(&s)==DSIM_OK && listings.at(s.item).price==3000);
    assert(!nativefamilies::aliases.add(s.item,"hooklift"));
    s.owner="Other";assert(api->publish(&s)==DSIM_COLLISION);
    s.owner="Lab";s.description="New";assert(api->publish(&s)==DSIM_COLLISION);
    s.item="old_alias";assert(nativefamilies::aliases.add(s.item,"hooklift"));
    assert(api->publish(&s)==DSIM_COLLISION && !listings.count(s.item));
    s.item="external";assert(registerOffer("Other",s.item,"Old",1,1));
    assert(api->publish(&s)==DSIM_COLLISION && listings.at(s.item).owner=="Other");
    s.item="concurrent";auto rival=s;rival.owner="Other";
    int a=0,b=0;
    std::thread first([&]{a=api->publish(&s);}),second([&]{b=api->publish(&rival);});
    first.join();second.join();
    assert((a==DSIM_OK&&b==DSIM_COLLISION)||(a==DSIM_COLLISION&&b==DSIM_OK));

    // Rotated underbody point, negative world origin and a fixed reference column.
    DirtyTerrainGrid grid{43,-1,-2,.25,128,128};
    DirtySimPoint points[]={{0,{.5,-.4,.25}},{DSIM_WORLD,{-.99,1.,-1.99}}};
    DirtySimSurface samples[2]{};
    auto pose=[](int i,DirtyVehiclePose& out){
        out={{1,2,3},{0,0,-1},{0,1,0},{1,0,0}};return i==0;
    };
    int reading=DTERR_OK;
    auto terrain=[&](uint64_t site,uint32_t,uint32_t,DirtyTerrainSample* sample){
        assert(site==43);sample->elevation=1.5;sample->packing=29491;return reading;
    };
    auto check=[&](){return dirtysimadapter::project(grid,80,points,2,samples,pose,terrain);};
    assert(check()==DSIM_OK && samples[0].x==9 && samples[0].z==18);
    assert(samples[0].site==43 && samples[0].tick==80 && samples[0].column.packing==29491);
    assert(std::abs(samples[0].clearance-.1)<1e-10 && samples[1].clearance==-.5);
    assert(samples[1].x==0 && samples[1].z==0);
    reading=DTERR_STALE;assert(check()==DSIM_STALE);reading=DTERR_OK;
    points[1].at.x=-1.01;assert(check()==DSIM_OUTSIDE);
    points[1].at.x=31;assert(check()==DSIM_OUTSIDE);
    points[1].at.x=NAN;assert(check()==DSIM_INVALID);
    points[1].at.x=0;points[0].body=42;assert(check()==DSIM_UNAVAILABLE);
    assert(api->surface(1,30,points,65,samples)==DSIM_INVALID);
    assert(api->surface(1,30,points,0,samples)==DSIM_INVALID);
    puts("PASS simulation SDK registration, conflict rollback, route isolation and surface arithmetic");
}
