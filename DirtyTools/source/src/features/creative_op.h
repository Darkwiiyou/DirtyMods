#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

// The native edit dispatcher copies an operation before recording it. Its
// constructor establishes string ownership, vectors and all tool defaults.
namespace creative {
inline constexpr int boulderVariant=1;
enum class Object { Tree, Rock };
inline constexpr const char* species[] = {"pine", "birch", "oak"};
struct alignas(32) Operation {
    std::byte data[0x8a0];
    template<class T> void put(size_t offset, T value) {
        std::memcpy(data + offset, &value, sizeof value);
    }
    bool shortString(size_t offset, const char* value) {
        const auto length = std::strlen(value);
        void* storage;
        std::memcpy(&storage, data + offset, sizeof storage);
        if (storage != data + offset + 16 || length >= 16) return false;
        std::memcpy(storage, value, length + 1);
        put(offset + 8, length);
        return true;
    }
    bool configure(Object object, int kind, float size, float x, float z, int tick, float heading=0, float elevation=0) {
        if (!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(size) || !std::isfinite(heading) || !std::isfinite(elevation) ||
            kind < 0 || kind >= 3 || size < 0.25f || size > 3.f || tick < 0) return false;
        const bool tree = object == Object::Tree;
        if (!shortString(8, tree ? "tree" : "rock")) return false;
        if (tree && !shortString(0xf8, species[kind])) return false;
        put(0, tick);
        put<uint8_t>(0x28, tree ? 47 : 50);
        put(0x448, tick > 0 ? tick : 1);
        put(0x50, x);
        put(0x54, z);
        // Both editor tools accept a world-space XYZW orientation. Rock edits
        // additionally carry the absolute center height and hull variant.
        put<uint8_t>(0x604, 1);
        put(0x5f4, 0.f); put(0x5f8, std::sin(heading*0.5f));
        put(0x5fc, 0.f); put(0x600, std::cos(heading*0.5f));
        if (tree) put(0x118, size);
        else {
            put(0x5ec, elevation);
            put(0x610, boulderVariant);
            put(0x454, 1.f);  // one rock per click
            put(0x304, 0.25f); // clearance from existing boulders
            put(0x58, 0.f);   // no scatter radius
            put(0x700, 0.f);  // sit on the terrain surface
            put(0x704, 0.f);
            put(0xec, size);
            put(0xf0, size);
            put(0xf4, size);
        }
        return true;
    }
};
static_assert(sizeof(Operation) == 0x8a0);
}
