#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace game {
    // Normalize native array lengths at the boundary. Never infer the layout from pointer values.
    inline bool ArrayEnd(bool counted, uintptr_t begin, uintptr_t& end, size_t stride) {
        if (!counted) return true;
        if (!stride || (!begin && end) || end > (UINTPTR_MAX - begin) / stride) return false;
        end = begin + end * stride;
        return true;
    }
    inline bool ArrayBounds(bool counted, uintptr_t begin, uintptr_t& end, uintptr_t& cap, size_t stride) {
        return end <= cap && ArrayEnd(counted, begin, end, stride) && ArrayEnd(counted, begin, cap, stride);
    }

    // Use on a local copy. The native owner keeps its original representation.
    template<class Range>
    bool NormalizeArray(Range& view, bool counted, size_t stride) {
        static_assert(sizeof(view)==3*sizeof(uintptr_t));
        uintptr_t bounds[3];
        memcpy(bounds,&view,sizeof view);
        if(!ArrayBounds(counted,bounds[0],bounds[1],bounds[2],stride))return false;
        memcpy(&view,bounds,sizeof view);
        return true;
    }
}
