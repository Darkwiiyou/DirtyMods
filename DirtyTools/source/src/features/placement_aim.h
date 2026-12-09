#pragma once
#include "../game.h"
#include <cmath>

namespace placement {
struct Aim {
    game::Vec3 target{};
    float yaw=0;
    bool valid=false, rotating=false, released=false;
    float releaseX=0, releaseY=0;

    void begin(float angle=0) { *this={}; yaw=angle; }
    // While R is held the pivot stays in world space. A click immediately
    // after release still confirms that pivot until the mouse moves again.
    bool update(bool hold, float dx, float x, float y, const game::Vec3* terrain) {
        if (hold && (valid || terrain)) {
            if (!valid) { target=*terrain; valid=true; }
            if (rotating && std::isfinite(dx)) yaw=std::remainder(yaw+dx*0.012f,6.283185307f);
            rotating=true; released=false; return true;
        }
        if (rotating) { rotating=false; released=true; releaseX=x; releaseY=y; }
        if (released && std::abs(x-releaseX)<1.f && std::abs(y-releaseY)<1.f) return valid;
        released=false;
        valid=terrain!=nullptr;
        if (valid) target=*terrain;
        return valid;
    }
};
}
