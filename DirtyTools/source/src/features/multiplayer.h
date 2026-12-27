#pragma once
#include "session_policy.h"
#include "../game.h"

namespace mp {
inline Role role(int* number=nullptr) {
    if (!game::Session()) return Role::None;
    const auto& b=game::B();
    unsigned char net=0,guest=0;
    int player=-1;
    const bool ok=game::FullRuntimeSupported() && b.networked && b.guest && b.local_player &&
        game::Read(b.networked,net) && game::Read(b.guest,guest) && game::Read(b.local_player,player);
    if (number) *number=player;
    return classify(ok,net,guest,player);
}
inline bool simulatedHere(size_t slot) {
    int me=-1;
    const Role r=role(&me);
    return controls(r,me,online(r) ? game::Owner(slot) : -1);
}
const char* status();
void update();
long long editSite();

bool allowed(Kind kind);
const char* send(const Request& request);
const char* applyTerrain(const Request& request,game::Vec3 ground);
const char* applyCreative(const Request& request,game::Vec3 ground);
}
