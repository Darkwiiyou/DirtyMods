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
        0x59d8b0,0x4b3210,0x59d8d4,0x59d8f3,0x59d919,0x59da45,
        0x59da5d,0x59da90,0x59de61,0x59de6e,0xe9ff1,0x135e103,
        0x135cde0,0x135ccf7,0x135cd10,0x135d205};
    memcpy(data.data(),reinterpret_cast<const void*>(base),4096);
    for(auto at:checks) memcpy(data.data()+at,reinterpret_cast<const void*>(base+at),17);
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
