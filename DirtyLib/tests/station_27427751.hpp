// The image check reads bytes only. The station checks call local fixtures.
namespace stationTest {
void checkImage(uintptr_t base) {
    assert(station3::matchesLayout(base));
    allocate=malloc;
    release=free;
    assert(dirtycore::failure && !station3::select(base));
    dirtycore::failure=nullptr;
    allocate=nullptr;
    assert(!station3::select(base));
    allocate=malloc;
    assert(station3::select(base) && stationLayout==&stationStaging3 && image==base);
    stationLayout=nullptr;
    image=0;
    dirtycore::failure="Build selection in progress";

    // Change one byte at a time in a non-executable copy of the relevant regions.
    std::vector<unsigned char> data(game::staging3::imageSize);
    const uintptr_t checks[] = {stationStaging3.catalogue,stationStaging3.shipments,stationStaging3.insert,
        stationStaging3.items,stationStaging3.board,0x550a2a,0x550a6c,0x550ba1,0x550bab,0x550bd0,
        0x550fa2,0x550fe7,0xe84c0,0x13b9e6a,0x13feb6a,0x13fc008,0x13fc062,0x13fc30c,0x13fc31c};
    memcpy(data.data(),reinterpret_cast<const void*>(base),4096);
    for(auto at:checks) memcpy(data.data()+at,reinterpret_cast<const void*>(base+at),16);
    auto copyBase=reinterpret_cast<uintptr_t>(data.data());
    assert(station3::matchesLayout(copyBase));
    for(auto at:checks) {
        data[at]^=1;
        assert(!station3::matchesLayout(copyBase));
        data[at]^=1;
    }
    puts("PASS station entries and layout, rejected changed code and missing allocator");
}

#include "station_fixture.hpp"
