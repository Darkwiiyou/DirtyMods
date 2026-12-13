#include "../src/native_family_dispatch.h"
#include <cstddef>
#include <initializer_list>
using namespace nativefamilies;
#include <cassert>
#include <stdexcept>

namespace {
struct Placement {
    NativeString family;
    char other[0x150 - sizeof(NativeString)];
    NativeString variant;
};
static_assert(offsetof(Placement, variant) == 0x150);
void copyShort(NativeString& dest, const char* id) {
    assert(std::strlen(id) < sizeof(dest.small));
    std::strcpy(dest.small, id);
    dest.data = dest.small;
    dest.size = std::strlen(id);
}
Aliases aliases;
const char* expected;
const char* expectedFamily;
int calls;
void* stock(void* result, void*, Request* request) {
    ++calls;
    assert(!aliases.variant(expectedFamily, nullptr, copyShort));
    assert(std::strcmp(request->item.data, "unknown_item") == 0);
    return result;
}
void* dispatch(void* result, void* site, Request* request) {
    ++calls;
    Placement local{};
    auto record = request->placement ? static_cast<Placement*>(request->placement) : &local;
    const auto& family = request->placement ? record->family : request->item;
    assert(std::strcmp(family.data, expectedFamily) == 0);
    assert(!std::strcmp(aliases.variant(expectedFamily, record, copyShort), expected));
    assert(!std::strcmp(record->variant.data, expected));
    Request nested{};
    copyShort(nested.item, "unknown_item");
    assert(aliases.spawn(result, site, &nested, stock, copyShort) == result);
    assert(!strcmp(aliases.variant(expectedFamily, nullptr, copyShort), expected));
    return result;
}
void* fail(void*, void*, Request*) { throw std::runtime_error("delivery failed"); }
}
int main() {
    const char* variants[][2] = {{"compactor_wp12","compactor"},{"compactor_wp20","compactor"},
        {"compactor_wp25","compactor"},{"compactor_wg20","compactor"},{"k1m_dozer","dozer"},
        {"k1m_hauler","hauler"},{"hooklift_paving","hooklift"}};
    for (const auto& row : variants) {
        expected = row[0];
        expectedFamily = row[1];
        assert(aliases.add(expected, expectedFamily));
        assert(aliases.add(expected, expectedFamily));
        assert(!aliases.add(expected, "other"));
        Request request{};
        copyShort(request.item, expected);
        assert(aliases.spawn(&calls, nullptr, &request, dispatch, copyShort) == &calls);
        assert(!aliases.variant(expectedFamily, nullptr, copyShort) && !strcmp(request.item.data, expected));
        try {
            aliases.spawn(nullptr, nullptr, &request, fail, copyShort);
            assert(false);
        } catch (const std::runtime_error&) {}
        assert(!aliases.variant(expectedFamily, nullptr, copyShort) && !strcmp(request.item.data, expected));
        for (const char* family : {expected, expectedFamily, ""}) {
            Placement saved{};
            copyShort(saved.family, family);
            copyShort(saved.variant, expected);
            request.placement = &saved;
            assert(aliases.spawn(&calls, nullptr, &request, dispatch, copyShort) == &calls);
            assert(!strcmp(saved.family.data, expectedFamily));
            assert(!strcmp(aliases.variant(expectedFamily, &saved, copyShort), expected));
            assert(!aliases.variant("unrelated", &saved, copyShort));
        }
    }
    assert(calls == 56);
}
