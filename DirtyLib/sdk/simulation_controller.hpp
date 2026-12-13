#pragma once

#include "dirtyruntime.h"
#include <array>
#include <cmath>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

namespace dirtysim {

// Omit a channel to give it back to the game. Zero actively overrides it.
struct CabCommand {
    std::optional<float> travel, turn, brake, serviceBrake, lift, tilt;
};

struct CabObservation {
    const DirtyRuntimeEvent& event;
    const DirtyVehicleApi& vehicles;
    DirtyVehiclePose body0;
    double seconds;  // elapsed observed ticks / 60, never a solver time step
};

// One controller per owner/item and control set. State belongs to one continuous
// seated lifetime. Call only from the observed runtime's game-thread callback.
template<class State>
class ObservedController {
public:
    using Step = CabCommand (*)(State&, const CabObservation&);

    ObservedController(const DirtyVehicleApi* vehicles, const char* owner, const char* item,
                       Step step, int64_t maxGapTicks = 6)
        : api_(vehicles), owner_(owner ? owner : ""), item_(item ? item : ""),
          step_(step), maxGap_(maxGapTicks) {}
    ObservedController(const ObservedController&) = delete;
    ObservedController& operator=(const ObservedController&) = delete;

    bool valid() const {
        return api_ && api_->size >= sizeof(*api_) && api_->version == 1 &&
               api_->enumerate && api_->seat && api_->atSlot && api_->pose &&
               api_->axis && api_->clearAxis && step_ && maxGap_ > 0 &&
               identifier(owner_, 79) && identifier(item_, 80);
    }

    // The subscriber owns the token and context lifetime. Use only the table
    // from DirtyLib_GetObservedRuntimeAPI(1). See SIMULATION_CONTROLLERS.md.
    uint64_t subscribe(const DirtyRuntimeApi* observed, const char* channel) {
        if (stopped_ || !valid() || !observed || observed->size < sizeof(*observed) ||
            observed->version != 1 || !observed->subscribe ||
            !observed->unsubscribe || !observed->status) return 0;
        DirtyRuntimeStatus status{};
        status.size = sizeof(status);
        if (!observed->status(&status) || status.state != DIRTY_RUNTIME_READY) return 0;
        return observed->subscribe(owner_.c_str(), channel, dispatch, this);
    }

    // Final release before unsubscribing. Never call on a worker or in DllMain.
    void stop() {
        stopped_ = true;
        reset(true);
    }

private:
    inline static constexpr std::array<const char*, 6> channels_ =
        {"travel", "turn", "brake", "service_brake", "lift", "tilt"};
    const DirtyVehicleApi* api_;
    const std::string owner_, item_;
    const Step step_;
    const int64_t maxGap_;
    std::optional<State> state_;
    DirtyVehicle seat_ = 0;
    uint64_t epoch_ = 0, revision_ = 0;
    int64_t tick_ = -1;
    std::array<bool, channels_.size()> owned_{};
    bool stopped_ = false, foreign_ = false;

    static bool identifier(const std::string& s, size_t limit) {
        if (s.empty() || s.size() > limit) return false;
        for (char c : s) if (!(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') &&
            !(c >= '0' && c <= '9') && c != '_' && c != '.' && c != '-') return false;
        return true;
    }

    // Cache only a conclusive class mismatch. A transient roster failure is
    // retried on a later observation instead of disabling a valid controller.
    bool identify(DirtyVehicle seat) {
        int count = api_->enumerate(nullptr, 0);
        if (count <= 0 || count > 1024) return false;
        std::vector<DirtyVehicleInfo> records(count);
        if (api_->enumerate(records.data(), uint32_t(count)) != count) return false;
        for (const auto& v : records) {
            if (v.handle != seat) continue;
            if (v.slot < 0 || api_->atSlot(v.slot) != seat) return false;
            foreign_ = std::memcmp(v.vehicleClass, item_.c_str(), item_.size() + 1) != 0;
            return true;
        }
        return false;
    }

    void reset(bool live) {
        for (size_t i = 0; i < channels_.size(); ++i) {
            if (live && owned_[i]) api_->clearAxis(owner_.c_str(), seat_, channels_[i]);
            owned_[i] = false;
        }
        state_.reset();
        foreign_ = false;
        tick_ = -1;
        seat_ = 0;
    }

    bool apply(const CabCommand& cmd) {
        const std::array<std::optional<float>, channels_.size()> fields =
            {cmd.travel, cmd.turn, cmd.brake, cmd.serviceBrake, cmd.lift, cmd.tilt};
        if (cmd.brake && cmd.serviceBrake) return false;
        for (const auto& v : fields)
            if (v && (!std::isfinite(*v) || std::abs(*v) > 1.0f)) return false;
        for (size_t i = 0; i < fields.size(); ++i) {
            if (fields[i]) {
                if (!api_->axis(owner_.c_str(), seat_, channels_[i], *fields[i])) return false;
                owned_[i] = true;
            } else if (owned_[i]) {
                if (!api_->clearAxis(owner_.c_str(), seat_, channels_[i])) return false;
                owned_[i] = false;
            }
        }
        return true;
    }

    void observe(const DirtyRuntimeEvent& e) {
        // LEAVE and REWIND invalidate handles before notification. The runtime
        // discards old instance overrides. Never send a command into a new epoch.
        if (!e.active || !e.epoch || (e.flags & DIRTY_RUNTIME_LEAVE)) {
            reset(false);
            return;
        }
        const bool same = e.epoch == epoch_ && !(e.flags & DIRTY_RUNTIME_REWIND);
        if (!e.focused || !e.seat || e.tick < 0 || (e.flags & DIRTY_RUNTIME_TICK)) {
            reset(same);
            return;
        }
        if (!same || e.seat != seat_ || e.rosterRevision != revision_ ||
            (e.flags & (DIRTY_RUNTIME_ENTER | DIRTY_RUNTIME_SEAT |
                        DIRTY_RUNTIME_ROSTER | DIRTY_RUNTIME_FOCUS))) {
            reset(same);
        }
        if (foreign_ || !(e.flags & DIRTY_RUNTIME_OBSERVED)) return;
        if (e.tick == tick_) return;
        if (api_->seat() != e.seat) { reset(true); return; }
        DirtyVehiclePose pose{};
        // pose requires the runtime to match a registered format-2 definition.
        if (!api_->pose(e.seat, 0, &pose)) { reset(true); return; }
        if (tick_ < 0 || e.deltaTicks <= 0 || e.deltaTicks > maxGap_ ||
            e.tick - tick_ != e.deltaTicks) {
            reset(true);
            if (!identify(e.seat)) return;
            epoch_ = e.epoch;
            revision_ = e.rosterRevision;
            seat_ = e.seat;
            tick_ = e.tick;  // wait for one continuous interval before commanding
            return;
        }
        tick_ = e.tick;
        if (!state_) state_.emplace();
        auto cmd = step_(*state_, {e, *api_, pose, double(e.deltaTicks) / 60.0});
        if (!stopped_ && !apply(cmd)) reset(true);
    }

    static void dispatch(const DirtyRuntimeEvent* e, void* context) {
        auto& self = *static_cast<ObservedController*>(context);
        if (self.stopped_) return;
        try {
            if (!e || e->size < sizeof(*e)) { self.reset(true); return; }
            self.observe(*e);
        } catch (...) {
            self.stop();
            throw; // DirtyLib quarantines this subscriber and records the failure.
        }
    }
};
} // namespace dirtysim
