#pragma once
#include "../game.h"
#include <initializer_list>

namespace placement {
using BodyAttachmentCheck = bool(*)(uintptr_t, int);

// Staging 27267753 checks the belt body before an edit, then unhooks both
// chain ends. The editor leaves attachments intact and asks for release.
inline bool bodyAttached27267753(uintptr_t session, int body) {
    int beltBody;
    uintptr_t chains[3];
    if (body < 0 || !game::ReadAt(session + 0x1146C, beltBody) || beltBody == body ||
        !game::ReadAt(session + 0x110D0, chains)) return true;

    constexpr uintptr_t stride = 0x420;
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

inline BodyAttachmentCheck bodyAttachmentCheck(const game::Build& build) {
    if (game::Fn(build.rock_chain_release)) return bodyAttached27267753;
    return reinterpret_cast<BodyAttachmentCheck>(game::Fn(build.rock_held));
}
}
