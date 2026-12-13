// Compile-only client example. The client supplies the two profiles, private
// hooklift specification and owner folder as described in SIMULATION.md.
#include "simulation_client.hpp"
#include <cstring>

namespace yard {
int publishOne(const DirtySimSpec& spec) {
    const auto sim=dirtySimulation();
    if(!sim)return DSIM_UNSUPPORTED;
    DirtySimPlan plan{sizeof(plan)};
    const int status=sim->plan(&spec,&plan);
    return status==DSIM_OK ? sim->publish(&spec) : status;
}

int publishHooklift() {
    DirtySimSpec truck{sizeof(truck),DSIM_HOOKLIFT,DSIM_FAMILY_PHYSICS,
        "YardFleet","yard_lift","Yard hooklift",100000.f,nullptr};
    return publishOne(truck);
}

int publishCustomTruck() {
    DirtySimSpec truck{sizeof(truck),DSIM_PROFILE,
        DSIM_PROFILE_BODIES|DSIM_SURFACE_SAMPLES|DSIM_CAB_AXES,
        "YardFleet","yard_truck","Yard truck",120000.f,nullptr};
    return publishOne(truck);
}

struct Observation {
    DirtySimInstance instance;
    DirtySimSurface ground;
    DirtySimHub hub;
    bool hasHub;
};

// Pass an actual point from this truck's inspected body layout. Only call
// from the observed game-thread callback. Discard the result on any error.
int observeTruck(const DirtySimulationApi& sim,DirtyVehicle vehicle,
                 const DirtySimPoint& point,Observation& out) {
    Observation next{};
    next.instance.size=sizeof(next.instance);
    auto rc=sim.inspect(vehicle,&next.instance);
    if(rc!=DSIM_OK)return rc;
    if(!next.instance.registered || next.instance.backend!=DSIM_PROFILE ||
       std::strcmp(next.instance.item,"yard_truck"))return DSIM_UNSUPPORTED;
    const auto tick=next.instance.tick;
    rc=sim.surface(vehicle,tick,&point,1,&next.ground);
    if(rc!=DSIM_OK)return rc;
    if(next.instance.wheelCount){
        next.hub.size=sizeof(next.hub);
        rc=sim.hub(vehicle,tick,0,&next.hub);
        if(rc==DSIM_STALE)return rc;
        next.hasHub=rc==DSIM_OK;
    }
    out=next;
    return DSIM_OK;
}
}
