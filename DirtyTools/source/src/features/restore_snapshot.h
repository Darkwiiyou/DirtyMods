#pragma once
#include "../game.h"
#include "earthworks_math.h"
#include <memory>
#include <new>

namespace earth {
// The game first builds the site, then writes the saved overlay into the same
// array. Keep a private copy only for the lifetime of that specific grid.
class RestoreSnapshot {
    std::unique_ptr<Cell[]> data;
    uintptr_t owner=0, base=0;
    uint32_t width=0, depth=0;
    int x=0,z=0;
public:
    void clear() { data.reset(); owner=0; }
    bool capture(uintptr_t session, size_t budget) {
        clear();
        const auto& t=game::B().terrain;
        const auto ground=session+game::B().ground;
        uintptr_t span[3]{};
        int origin[2]{};
        uint32_t across=0;
        if (!session || !game::ReadAt(ground+t.width,width) || !game::ReadAt(ground+t.depth,depth) ||
            !width || !depth || width>16384 || depth>16384 || width%32 || depth%32 ||
            !game::ReadAt(ground+t.blocks_per_row,across) || across!=width/32 ||
            !game::ReadAt(ground+t.origin,origin) || origin[0]%32 || origin[1]%32 ||
            !game::ReadArrayAt(ground+t.base_cells,span,sizeof(Cell)) || !span[0]) return false;
        const size_t count=size_t(width)*depth, bytes=count*sizeof(Cell);
        if (bytes>budget || span[1]-span[0]!=bytes) return false;
        std::unique_ptr<Cell[]> copy(new(std::nothrow) Cell[count]);
        if (!copy || !game::CopyIn(span[0],copy.get(),bytes)) return false;
        owner=session; base=span[0]; x=origin[0]; z=origin[1];
        data=std::move(copy);
        return true;
    }
    const Cell* match(uintptr_t session,uintptr_t address,uint32_t w,uint32_t d,double x0,double z0) const {
        return owner==session && address==base && w==width && d==depth && x0==x*.25 && z0==z*.25
            ? data.get() : nullptr;
    }
    size_t bytes() const { return data ? size_t(width)*depth*sizeof(Cell) : 0; }
};
inline RestoreSnapshot originalTerrain;
}
