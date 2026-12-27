#include "multiplayer.h"
#pragma once
#include "creative_schedule.h"
#include "teleport.h"
#include "../log.h"
#include <iterator>

namespace creative {
// The simulation step tests the first byte of the state. Since 27634278
// the site holds a pointer there, so its low byte says nothing about mode.
inline bool simulationMode(unsigned char& mode) {
    if (!game::B().indirect_simulation_mode) return game::Read(0,mode);
    uintptr_t state=0;
    return game::Read(0,state) && state>=0x10000 && game::ReadAt(state,mode);
}

// Staging5 checks the first pointer of the rebuild state when it exists.
inline bool rebuildIdle() {
    const auto& b=game::B();
    uintptr_t worker=0;
    if (!game::Read(b.creative_rebuild,worker)) return false;
    if (!worker) return true;
    uintptr_t task=0;
    return b.indirect_rebuild && game::ReadAt(worker,task) && !task;
}

// Compare occupied bytes so vector reallocation alone cannot report a placement.
inline bool readSchedule(uintptr_t offset, Schedule& rows) {
    const auto& b=game::B();
    return game::Read(offset,rows) && game::ArrayBounds(game::B().counted_arrays,
        rows.begin,rows.end,rows.capacity,editStride(b.compact_edits)) && rows.valid(editStride(b.compact_edits));
}
inline bool rosterBytes(uintptr_t offset, size_t& bytes) {
    uintptr_t bounds[3]{};
    if (!game::ReadArray(offset,bounds,offset==game::B().trees ? game::B().tree_stride : 0x480) || bounds[0] > bounds[1] || bounds[1] > bounds[2]) return false;
    bytes = bounds[1] - bounds[0];
    return true;
}

struct Edit {
    uintptr_t session{}, row{}, roster{};
    long long site{};
    int tick{};
    size_t before{};
};

inline const char* scheduleEdit(Edit& pending, Object object, int kind, float size, const game::Vec3& hit, float heading=0,
                                const float* treeRotation=nullptr) {
    if (!mp::authority(mp::role()) || !game::OnMainThread()) return "Only the site host can place objects.";
    const auto& b = game::B();
    using Init = void (*)(void*);
    using Append = void (*)(uintptr_t, const Operation*);
    auto init = reinterpret_cast<Init>(game::Fn(b.creative_init));
    auto destroy = reinterpret_cast<Init>(game::Fn(b.creative_destroy));
    auto append = reinterpret_cast<Append>(game::Fn(b.creative_append));
    if (!init || !destroy || !append || !game::Fn(b.creative_reader)) return "Site scheduling unavailable.";
    unsigned char mode = 1, busy = 1;
    int now = -1;
    Schedule rows{};
    if (!simulationMode(mode)) return "Could not read the site simulation mode.";
    if (mode) return "Site simulation is inactive.";
    if (!game::Read(b.creative_tick,now) || !nextTick(now)) return "Site simulation tick is unavailable.";
    if (!rebuildIdle() || !game::Read(b.creative_busy, busy) || busy)
        return "Site rebuild in progress.";
    if (!readSchedule(b.creative_schedule, rows) ||
        (rows.end-rows.begin)/editStride(b.compact_edits) >= 65536) return "Site edit schedule unavailable.";
    Edit edit{};
    edit.session = game::Session();
    edit.site = mp::editSite();
    edit.tick = nextTick(now);
    edit.roster = object == Object::Tree ? b.trees : b.rocks;
    if (!edit.site || !rosterBytes(edit.roster, edit.before)) return "Site objects unavailable.";
    Operation op{};
    init(&op);
    const bool valid = op.configure(object, kind, size, float(hit.x), float(hit.z), edit.tick, heading, float(hit.y), b.compact_edits);
    if (valid && object==Object::Tree && treeRotation)
        std::memcpy(op.data+rotationOffset(b.compact_edits),treeRotation,4*sizeof(float));
    if (valid) append(edit.session + b.creative_schedule, &op);
    destroy(&op);
    if (!valid) return "Invalid placement.";
    Schedule after{};
    if (!readSchedule(b.creative_schedule, after) ||
        after.end-after.begin != rows.end-rows.begin+editStride(b.compact_edits)) return "Could not confirm the queued edit.";
    edit.row = after.end-editStride(b.compact_edits);
    pending = edit;
    return "Queued for the next simulation tick.";
}

// The returned slot is the delivery ID. A class match alone could pick a pipe
// that was already on site. Snapshot occupied slots before asking the station.
inline const char* deliver(int item, game::Vec3 hit, float heading) {
    const auto& b = game::B();
    if (!mp::authority(mp::role()) || !game::OnMainThread() ||
        item<0 || item>=int(std::size(shopItems))) return "Invalid or unauthorized delivery.";
    auto address = game::Fn(b.creative_deliver);
    if (!address || !game::Fn(b.place_at)) return "Station delivery unavailable on this build.";
    if (game::Seat() >= 0) return "Step out of the cab to place shop items.";
    const size_t n = game::MachineCount();
    uintptr_t start = 0, occupied[1024]{};
    if (!n || n > std::size(occupied) || !game::Read(b.machines, start) ||
        !game::CopyIn(start, occupied, n*sizeof(*occupied))) return "Could not read the site roster.";
    const char* id = shopItems[item].id;
    // libstdc++ string passed by const reference. The native reader copies the
    // identifier; long identifiers use caller-owned external storage.
    struct Name { const char* data; size_t size; union { char local[16]; size_t capacity; }; } name{};
    name.size = std::strlen(id);
    if (name.size < sizeof(name.local)) {
        std::memcpy(name.local, id, name.size+1);
        name.data = name.local;
    } else { name.data = id; name.capacity = name.size; }
    using CanDeliver = const char* (*)(uintptr_t, int, const Name*);
    using Deliver = int (*)(uintptr_t, const Name*, void*, bool);
    auto canDeliver = reinterpret_cast<CanDeliver>(game::Fn(b.can_spawn));
    if (!canDeliver) return "Station eligibility unavailable.";
    if (auto why = canDeliver(game::Session(), 0, &name)) return why;
    const int slot = reinterpret_cast<Deliver>(address)(game::Session(), &name, nullptr, false);
    if (slot < 0) return "Station refused delivery. Check for clear delivery space.";
    if (size_t(slot) >= game::MachineCount() || (size_t(slot) < n && occupied[slot]) || !game::Machine(slot))
        return "No fresh delivery slot confirmed. Nothing moved.";
    char actual[64]{};
    const bool identified = game::MachineClass(slot, actual, sizeof actual);
    if (!identified || !matchesDelivery(id, actual)) {
        Log("Creative delivery %s slot %d: class %s",id,slot,identified ? actual : "<unreadable>");
        return "Delivery class unconfirmed. Item left at the delivery spot.";
    }
    if (!game::Place(slot, hit, heading)) return "Move refused. Item left at the delivery spot.";
    game::Vec3 at{};
    if (!game::MachinePos(slot, at)) return "Delivered. Target position unconfirmed.";
    Log("Creative delivery %s slot %d: target X %.2f Z %.2f, actual X %.2f Z %.2f, yaw %.3f",
        id,slot,hit.x,hit.z,at.x,at.z,heading);
    if (!(std::hypot(at.x-hit.x, at.z-hit.z) < 2.0))
        return "Delivered. Target position unconfirmed.";
    return "Shop item placed.";
}

inline void finishEdit(Edit& edit, const char*& status, bool cancel = false) {
    if (!edit.row || !game::OnMainThread()) return;
    const auto& b=game::B();
    if (!mp::authority(mp::role()) || game::Session()!=edit.session || mp::editSite()!=edit.site) { edit={}; return; }
    int now=-1;
    if (!game::Read(b.creative_tick,now) || (!cancel && now>=edit.tick-1 && now<=edit.tick)) return;
    Schedule rows{};
    int tick=-1;
    if (readSchedule(b.creative_schedule,rows) && ownsTail(rows,edit.row,editStride(b.compact_edits)) &&
        game::ReadAt(edit.row,tick) && tick==edit.tick) {
        // Drop only our own last element; vector capacity stays game-owned.
        using Destroy = void(*)(uintptr_t);
        auto destroy = reinterpret_cast<Destroy>(game::Fn(b.creative_destroy));
        const auto end = b.counted_arrays ? (edit.row-rows.begin)/editStride(b.compact_edits) : edit.row;
        if (destroy && game::Write(b.creative_schedule+sizeof(uintptr_t),end)) destroy(edit.row);
    }
    size_t after=0;
    status = now>edit.tick && rosterBytes(edit.roster,after) && after>edit.before ?
        (edit.roster==b.trees ? "Tree added." : "Boulder added.") : "No new object confirmed.";
    Log("Creative scheduled tick %d: %s",edit.tick,status);
    edit={};
}
}
