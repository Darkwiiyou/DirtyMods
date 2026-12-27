#pragma once
#include <cstdint>

namespace mp {
enum class Role { None, Unknown, Solo, Host, Guest };

inline Role classify(bool readable, unsigned network, unsigned guest, int player) {
    if (!readable || network>1 || guest>1 || player<0 || player>15) return Role::Unknown;
    if (!player && !guest) return network ? Role::Host : Role::Solo;
    return network && guest && player ? Role::Guest : Role::Unknown;
}
inline bool authority(Role r) { return r==Role::Solo || r==Role::Host; }
inline bool online(Role r) { return r==Role::Guest || r==Role::Host; }
inline bool controls(Role r,int player,int simulator) {
    return r==Role::Solo || (online(r) && player>=0 && player<=15 && simulator==player);
}
enum class Kind : uint32_t { None, Restore, Compact, Tree, Boulder, Delivery };
struct Request {
    Kind kind{};
    int32_t item{};
    double x{},z{};
    float size{},yaw{};
};
}
