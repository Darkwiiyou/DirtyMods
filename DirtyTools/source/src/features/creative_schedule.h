#pragma once
#include "creative_op.h"
#include <limits>

namespace creative {
// The simulation walks this game-owned vector once per tick. Its normal edit
// handler waits for unfinished rebuilds before applying a nonzero-tick row.
struct Schedule {
    uintptr_t begin, end, capacity;
    bool valid(size_t stride=sizeof(Operation)) const {
        return (stride == editStride(false) || stride == editStride(true)) && begin <= end && end <= capacity && (begin || !capacity) &&
               (end-begin) % stride == 0 &&
               (capacity-begin) % stride == 0 &&
               (capacity-begin)/stride <= 65536;
    }
};
inline int nextTick(int tick) {
    return tick >= 0 && tick < std::numeric_limits<int>::max()-1 ? tick+1 : 0;
}
inline bool ownsTail(const Schedule& rows, uintptr_t row, size_t stride=sizeof(Operation)) {
    return rows.valid(stride) && row && row >= rows.begin && row < rows.end && rows.end-row == stride;
}
struct ShopItem { const char* id; const char* label; };
inline constexpr ShopItem shopItems[] = {
    {"pipe","Large creek pipe"}, {"pipe_small","Small ditch pipe"},
    {"forks","Pallet forks"}, {"breaker","Hydraulic breaker"}, {"rock_claw","Rock claw"},
    {"planing_bucket","Excavator planing bucket"}, {"rock_bucket","Excavator rock bucket"},
    {"loader_planing_bucket","Loader planing bucket"}, {"loader_rock_bucket","Loader rock bucket"}
};
inline bool matchesDelivery(const char* wanted, const char* actual) {
    return std::strcmp(wanted, actual)==0 ||
           (std::strcmp(wanted,"pipe_small")==0 && std::strcmp(actual,"pipe")==0);
}
}
