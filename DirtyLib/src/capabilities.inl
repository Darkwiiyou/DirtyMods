#include "../sdk/dirtycapabilities.h"

namespace dirtycaps {
int query(uint32_t service,DirtyCapability* out){
    if(!out||out->size<sizeof(*out)||!service||service>DIRTY_SERVICE_LAST)return 0;
    *out={sizeof(*out),service,1,0,DIRTY_CAP_STARTING,{}};
    auto result=[&](uint32_t state,const char* reason){
        out->state=state;
        std::strncpy(out->reason,reason,sizeof(out->reason)-1);
        return 1;
    };
    if(!runtimeadapter::initialized)return result(DIRTY_CAP_STARTING,"Build selection in progress");
    const bool legacy=nativeReady,staging=dirtyvehicles::staging;
    out->build=selectedBuild();
    if(service==DIRTY_SERVICE_CONTROLLER)
        return dirtycontroller::service().available()
            ? result(DIRTY_CAP_READY,"XInput available. Check each slot while focused")
            : result(DIRTY_CAP_UNSUPPORTED,"XInput unavailable");
    if(service==29)
        return result(DIRTY_CAP_UNSUPPORTED,"Reserved service");
    if(service==DIRTY_SERVICE_SETTINGS||service==DIRTY_SERVICE_TIMING)
        return result(DIRTY_CAP_READY,"Process-local service");
    if (dirtycore::candidate && dirtycore::failure)
        return result(DIRTY_CAP_UNSUPPORTED, dirtycore::failure);
    if(!out->build)return result(DIRTY_CAP_UNSUPPORTED,"Executable or adapter unavailable");
    if (!stationLayout && service != DIRTY_SERVICE_ACTIONS)
        return result(DIRTY_CAP_UNSUPPORTED, "Station layout or allocator unavailable");
    if (dirtycore::candidate && !staging && service != DIRTY_SERVICE_STATION && service != DIRTY_SERVICE_ACTIONS)
        return result(DIRTY_CAP_UNSUPPORTED, "Solo site layout check failed");
    if(service==DIRTY_SERVICE_SIMULATION_SDK)
        return staging ? result(DIRTY_CAP_READY,"Additive machine registration and solo observations. Check plan and per-instance results")
                       : result(DIRTY_CAP_UNSUPPORTED,"Requires a staging machine adapter");
    if(service==DIRTY_SERVICE_VERSIONED_SAVE) {
        if(stationLayout!=&stationStaging3 || !staging || !site3::savesEnabled)
            return result(DIRTY_CAP_UNSUPPORTED,"Requires the staging3 save and import layouts");
        if(!drops::enabled())return result(DIRTY_CAP_DISABLED,"VehicleDrops disables revision replay");
        if(!dirtyvehicles::messageThread || drops::saved::state==drops::saved::State::waiting)
            return result(DIRTY_CAP_STARTING,"Waiting for saved revisions");
        if(drops::saved::state==drops::saved::State::conflict)
            return result(DIRTY_CAP_CONFLICT,"Check DirtyLib.log and restore original revisions before loading a site");
        std::lock_guard guard(registryLock);
        for(const auto& [id,record]:drops::records) {
            if(!record.savedRevision) continue;
            auto it=listings.find(id);
            if(record.receipt.state!=DIRTY_DROP_PUBLISHED || it==listings.end() || it->second.pending)
                return result(DIRTY_CAP_CONFLICT,"Check DropStatusV1 for an unavailable saved revision");
        }
        return result(DIRTY_CAP_READY,"Verified revision replay available. Check each required item with DropStatusV1");
    }
    if(service==DIRTY_SERVICE_SAVE_MIGRATION)
        return result(DIRTY_CAP_UNSUPPORTED,"No migration for machines already purchased");
    if(service==DIRTY_SERVICE_IMPORT||service==DIRTY_SERVICE_ADDITIVE_REVISION){
        if(!staging)return result(DIRTY_CAP_UNSUPPORTED,"Live import requires a staging station build");
        if(!drops::enabled())return result(DIRTY_CAP_DISABLED,"Live drops are disabled");
        return dirtyvehicles::messageThread?result(DIRTY_CAP_READY,"Additive drops enabled; check individual result"):
            result(DIRTY_CAP_STARTING,"Waiting for the game message thread");
    }
    if(service==DIRTY_SERVICE_STATION||service==DIRTY_SERVICE_ACTIONS)
        return dirtyvehicles::messageThread?result(DIRTY_CAP_READY,"Game message service started; check individual request"):
            result(DIRTY_CAP_STARTING,"Waiting for the game message thread");
    if(service==DIRTY_SERVICE_NATIVE_FAMILIES){
        const int provider=nativefamilies::providerState;
        if(provider<0)return result(DIRTY_CAP_CONFLICT,"Native family provider could not attach");
        if(provider>0)return result(DIRTY_CAP_READY,"Family dispatcher attached; check individual reader and item registration");
        return result(DIRTY_CAP_REGISTER,"Check registration for the requested family and item");
    }
    if(service==DIRTY_SERVICE_VEHICLE_PANEL || service==DIRTY_SERVICE_ROAD_WHEELS){
        const bool panel=service==DIRTY_SERVICE_VEHICLE_PANEL;
        if(!(panel ? dirtypanel::supported() : dirtyroad::supported()))
            return result(DIRTY_CAP_UNSUPPORTED,"Vehicle adapter unavailable");
        const int provider=panel ? dirtypanel::provider.load() : dirtyroad::wheels.provider.load();
        if(provider<0)return result(DIRTY_CAP_CONFLICT,"Vehicle callback could not attach");
        if(!provider)return result(DIRTY_CAP_REGISTER,panel ? "Publish rows for the seated vehicle" : "Register a road wheel layout");
        if(!panel)return result(DIRTY_CAP_READY,"Check each road wheel registration");
    }
    if(service==DIRTY_SERVICE_TIPPER_CRADLE){
        if(!dirtytipper::supported())return result(DIRTY_CAP_UNSUPPORTED,"Requires the verified Tipper adapter");
        const int state=dirtytipper::registry.provider.load();
        if(state<0)return result(DIRTY_CAP_CONFLICT,"Tipper adapter could not attach");
        return state ? result(DIRTY_CAP_READY,"Tipper adapter active. Check each registration")
                     : result(DIRTY_CAP_REGISTER,"Register a Format 2 cradle to activate solo Tipper handling");
    }
    if(service==DIRTY_SERVICE_RUNNING_GEAR){
        if (!legacy && !runningGearReady)
            return result(DIRTY_CAP_UNSUPPORTED, "No running gear adapter for this build");
        std::lock_guard guard(dirtygear::mutex);
        if(dirtygear::conflict)return result(DIRTY_CAP_CONFLICT,"Running gear adapter rejected");
        return dirtygear::installed?result(DIRTY_CAP_READY,"Running gear provider installed"):
            result(DIRTY_CAP_REGISTER,"Register running gear to attach the provider");
    }
    if(!legacy&&!staging)return result(DIRTY_CAP_UNSUPPORTED,"Station edition without a solo site adapter");
    if(!staging&&(service==DIRTY_SERVICE_OUTLET||service==DIRTY_SERVICE_WHEEL_OWNER))
        return result(DIRTY_CAP_UNSUPPORTED,"Requires a staging station profile");
    if(service==DIRTY_SERVICE_SIMULATION){
        DirtyRuntimeStatus status{sizeof(status)};
        runtimeadapter::status(&status);
        if(status.state!=DIRTY_RUNTIME_READY)return result(status.state,status.reason);
    }
    if(!legacy&&(((service==DIRTY_SERVICE_ATTACHMENTS||service==DIRTY_SERVICE_WHEELS)&&!dirtyvehicles::currentProfile())||
        (service==DIRTY_SERVICE_WHEEL_DIAGNOSTICS&&!dirtydiagnostics::available())||service==DIRTY_SERVICE_CLASS_AXES||
        (service==DIRTY_SERVICE_MODEL_POSE&&!dt10tracks::profileAvailable())||
        (service==DIRTY_SERVICE_MACHINERY&&!machineryadapter::available())||
        (service==DIRTY_SERVICE_MATERIAL_TRANSFER&&!dirtymaterials::transfersAvailable())))
        return result(DIRTY_CAP_UNSUPPORTED,"No verified adapter for this operation on this build");
    if(service==DIRTY_SERVICE_MODEL_POSE||service==DIRTY_SERVICE_CLASS_AXES||
       (service==DIRTY_SERVICE_INSTANCE_AXES&&legacy)){
        int provider=service==DIRTY_SERVICE_MODEL_POSE?dirtyvehicles::poseProvider.load():dirtyvehicles::axisProvider.load();
        if(provider<0)return result(DIRTY_CAP_CONFLICT,"Native provider unavailable");
        if(!provider)return result(DIRTY_CAP_REGISTER,"Provider attaches on first use");
        if(service!=DIRTY_SERVICE_INSTANCE_AXES)return result(DIRTY_CAP_READY,"Provider attached");
    }
    if(service==DIRTY_SERVICE_MACHINERY||(service==DIRTY_SERVICE_INSTANCE_AXES&&staging)){
        if(machineryadapter::cabConflict)return result(DIRTY_CAP_CONFLICT,"Cab provider unavailable");
        if(!machineryadapter::hooked)return result(DIRTY_CAP_REGISTER,"Provider attaches on first compatible request");
    }
    if(GetCurrentThreadId()!=dirtyvehicles::messageThread)
        return result(DIRTY_CAP_GAME_THREAD,"Query from a game-thread callback to check the current site");
    dirtyvehicles::World world;
    if(!dirtyvehicles::currentWorld(world)){
        if(!dirtyvehicles::revisionMatches())return result(DIRTY_CAP_CONFLICT,"Site profile revision or anchor check failed");
        return result(DIRTY_CAP_SOLO_SITE,"A loaded local solo site is required");
    }
    if(service==DIRTY_SERVICE_TERRAIN||service==DIRTY_SERVICE_MATERIAL_PROPERTIES||
       service==DIRTY_SERVICE_MATERIAL_TRANSFER||service==DIRTY_SERVICE_OUTLET){
        if(dirtyterrain::current()!=DTERR_OK)return result(DIRTY_CAP_CONFLICT,"Site grid or ledger unavailable");
        if(dirtyterrain::context.poisoned)return result(DIRTY_CAP_CONFLICT,"Terrain rollback failed; reload the site");
        if(service!=DIRTY_SERVICE_TERRAIN){
            dirtymaterials::Catalog catalog;
            if(!dirtymaterials::readCatalog(catalog))return result(DIRTY_CAP_CONFLICT,"Material density calibration unavailable");
        }
        if(service==DIRTY_SERVICE_MATERIAL_TRANSFER){
            size_t count=0;
            if(!dirtymaterials::Native{}.range(count))return result(DIRTY_CAP_CONFLICT,"Invalid loose grain storage");
        }
        if(service==DIRTY_SERVICE_OUTLET&&!dirtyoutlet::available(0))
            return result(DIRTY_CAP_CONFLICT,"Native outlet or ledger unavailable, or unresolved emission");
    }
    if(service==DIRTY_SERVICE_OBSERVED_LIFECYCLE)return result(DIRTY_CAP_READY,"Sampled ticks only, no native physics phase");
    if(service==DIRTY_SERVICE_INSTANCE_AXES&&staging)return result(DIRTY_CAP_READY,"Format-2 cab levers only");
    return result(DIRTY_CAP_READY,"Solo game thread; check the operation result for this target");
}
}
extern "C" __declspec(dllexport) const DirtyCapabilityApi* DirtyLib_GetCapabilityAPI(uint32_t version){
    static const DirtyCapabilityApi api{sizeof(api),1,DIRTY_SERVICE_LAST,dirtycaps::query};
    return version==1?&api:nullptr;
}
extern "C" __declspec(dllexport) const DirtyRuntimeApi* DirtyLib_GetObservedRuntimeAPI(uint32_t version){
    static const DirtyRuntimeApi api{sizeof(api),1,runtimeadapter::observeSite,
        +[](const char* owner,uint64_t token){return runtimeadapter::observed.unsubscribe(owner,token);},
        +[](DirtyRuntimeStatus* out){return runtimeadapter::observed.status(out);}};
    return version==1?&api:nullptr;
}
extern "C" __declspec(dllexport) int DirtyLib_GetWheelOwnerV1(DirtyVehicle handle,int32_t wheel,int32_t* body){
    if(!dirtyvehicles::staging||!body||wheel<0||wheel>=64)return 0;
    auto row=dirtyvehicles::resolve(handle);
    if(!row||!row->definition)return 0;
    uintptr_t contact=0,entry=0;
    uint32_t owner=0;
    if(!dirtyvehicles::span(row->machine,dirtyvehicles::contactOffset(),dirtyvehicles::contactStride(),wheel,contact)||
       !game::ReadAt(contact,owner))return 0;
    const int selected=dirtywheels::bodyIndex(row->machine+dirtyvehicles::bodyOffset(),dirtyvehicles::bodyStride(),owner,
        [](uintptr_t at,auto& value){return game::ReadAt(at,value);},entry,game::B().counted_arrays);
    if(selected<0)return 0;
    *body=selected;return 1;
}
