#pragma once
#include "features/earthworks_math.h"
#include "game.h"

namespace dirtyterrain {
inline bool plainColumn(uintptr_t ground,uintptr_t levels,uint32_t width,uint32_t blockWidth,uint32_t cell){
    if(!levels)return true;
    uint32_t xCell=cell%width,zCell=cell/width;
    uint32_t block=zCell/32*blockWidth+xCell/32;
    uintptr_t ids[2]{};
    if(!game::ReadArrayAt(levels+24ull*block,ids,4))return false;
    if(ids[0]==ids[1])return true;
    uintptr_t pool[2]{};
    if(!ids[0]||ids[1]<ids[0]||(ids[1]-ids[0])%4||(ids[1]-ids[0])/4>256||
       !game::ReadArrayAt(ground+game::B().terrain.voxel_pool,pool,32*32*sizeof(earth::Cell))||!pool[0]||pool[1]<pool[0])return false;
    constexpr size_t slab=32*32*sizeof(earth::Cell);
    if((pool[1]-pool[0])%slab || (ids[1]-ids[0])/4>(pool[1]-pool[0])/slab)return false;
    uint32_t local=(zCell%32)*32+xCell%32;
    for(auto at=ids[0];at!=ids[1];at+=4){
        uint32_t layer;earth::Cell upper;
        if(!game::ReadAt(at,layer)||layer>=(pool[1]-pool[0])/slab||
           !game::ReadAt(pool[0]+slab*layer+sizeof(earth::Cell)*local,upper))return false;
        for(float h:upper.depth)if(h!=0)return false;
    }
    return true;
}
}
