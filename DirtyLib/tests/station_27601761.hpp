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
        0x58b7b0,0x4a26f0,0x58b7d4,0x58b7f3,0x58b819,0x58b945,
        0x58b95d,0x58b990,0x58bd61,0x58bd6e,0xe5ab1,0x133fc83,
        0x133e960,0x133e877,0x133e890,0x133ed85};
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
