#pragma once
#include "../game.h"
#include <initializer_list>

namespace placement {
using BodyAttachmentCheck = bool(*)(uintptr_t, int);

// The native edit checks the belt body and unhooks both chain ends.
// The editor leaves attachments intact and asks for release.
inline bool bodyAttached(uintptr_t session, int body, const game::Build& build) {
    int beltBody;
    uintptr_t chains[3];
    if (!session || body < 0 || !build.body_belt || !build.body_chains ||
        !game::ReadAt(game::FieldAddress(session, build.body_belt), beltBody) || beltBody == body ||
        !game::ReadAt(game::FieldAddress(session, build.body_chains), chains)) return true;

    constexpr uintptr_t stride = 0x420;
    if (!game::ArrayBounds(build.counted_arrays,chains[0],chains[1],chains[2],stride)) return true;
    if (chains[1] < chains[0] || chains[2] < chains[1] || (!chains[0] && chains[2]) ||
        (chains[1] - chains[0]) % stride || (chains[1] - chains[0]) / stride > 4096) return true;
    for (auto chain = chains[0]; chain < chains[1]; chain += stride) {
        for (auto endpoint : {chain, chain + 0x60}) {
            unsigned char type;
            int attachedBody;
            if (!game::ReadAt(endpoint, type)) return true;
            if (type == 2 && (!game::ReadAt(endpoint + 0x30, attachedBody) || attachedBody == body)) return true;
        }
    }
    return false;
}

inline BodyAttachmentCheck bodyAttachmentCheck() {
    const auto& build = game::B();
    if (build.body_chains && build.body_belt && game::Fn(build.rock_chain_release))
        return [](uintptr_t session, int body) { return bodyAttached(session, body, game::B()); };
    return reinterpret_cast<BodyAttachmentCheck>(game::Fn(build.rock_held));
}
}
