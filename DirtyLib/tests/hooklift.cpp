#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cassert>
#include <cstddef>
#include "staging3.h"
#include "../src/native_family_dispatch.h"

namespace dirtycore { bool matchesImage(uintptr_t){return false;} }
#include "../src/site_staging3.h"
namespace dirtycore { bool awaitSite(){return true;} }
bool latestExecutable() { return false; }
bool staging14317Executable() { return false; }
bool identifier(const char* id) { return id && *id; }

namespace nativefamilies {
Aliases aliases;
void assignKey(NativeString& out, const char* text) {
    out.size = strlen(text);
    assert(out.size < sizeof(out.small));
    strcpy_s(out.small, text);
    out.data = out.small;
}
}

int DirtyLib_RegisterNativeFamilyV1(const char* id, const char* family) {
    return nativefamilies::aliases.add(id, family);
}

#include "../src/hooklift.inl"

namespace {
using nativefamilies::NativeString;
using nativefamilies::Request;
using nativefamilies::aliases;
using nativefamilies::assignKey;
using namespace nativehooklift;

constexpr char id[] = "hooklift_mod";
constexpr char path[] = "machines/hooklift_mod.toml";
struct Placement {
    NativeString key;
    char beforeCarried[0x110 - sizeof(NativeString)];
    NativeString carried;
    char beforeVariant[0x150 - 0x110 - sizeof(NativeString)];
    NativeString variant;
};
static_assert(offsetof(Placement, carried) == 0x110 && offsetof(Placement, variant) == 0x150);

alignas(16) unsigned char block[0x9d0];
int stockReads = 0;
void* allocateFake(size_t size) {
    assert(size == sizeof block);
    return block;
}
SharedSpec* stock(SharedSpec* out, void*, SharedSpec*, const char*, void*, Reader) {
    ++stockReads;
    return out;
}
void* read(void* object, const NativeString* file) {
    assert(object == block + 0x10);
    assert(std::string_view(file->data, file->size) == path);
    return object;
}
void* create(void* out, void* site, Request* request) {
    auto placement = request->placement ? static_cast<Placement*>(request->placement)
                                        : static_cast<Placement*>(site);
    return findSpec(static_cast<SharedSpec*>(out), site, nullptr, family, placement, read);
}
}

int main() {
    assert(!DirtyLib_RegisterHookliftV1(id, path, "tipper"));
    assert(aliases.add(id, family));
    specs.emplace(id, Spec{path, "tipper"});
    originalFinder = stock;
    gameBase = reinterpret_cast<uintptr_t>(allocateFake) - 0x1ba5b40;

    Request request{};
    Placement placement{};
    SharedSpec result{};
    assignKey(request.item, id);
    const nativefamilies::Alias* spawned{};
    aliases.spawn(&result, &placement, &request, create, assignKey, false, &spawned);
    assert(spawned && spawned->id == id && spawned->family == family);
    assert(!strcmp(placement.variant.data, id) && !strcmp(placement.carried.data, "tipper"));
    assert(!strcmp(request.item.data, id));
    assert(result.object == block + 0x10 && result.owner == block);

    // The site reader can rebuild a saved head from its item without a placement.
    // It restores the body separately. Do not supply a second tipper.
    Placement restored{};
    aliases.spawn(&result, &restored, &request, create, assignKey, true, &spawned);
    assert(spawned && spawned->id == id && !strcmp(restored.variant.data, id));
    assert(!restored.carried.size && !strcmp(request.item.data, id));

    request.placement = &placement;
    assignKey(placement.key, family);
    for (auto saved : {"", "flatrack"}) {
        assignKey(placement.carried, saved);
        aliases.spawn(&result, nullptr, &request, create, assignKey, true, &spawned);
        assert(!spawned);
        assert(!strcmp(placement.carried.data, saved));
    }

    assignKey(placement.variant, "");
    aliases.spawn(&result, nullptr, &request, create, assignKey, true, &spawned);
    assert(!spawned && stockReads == 1);
}
