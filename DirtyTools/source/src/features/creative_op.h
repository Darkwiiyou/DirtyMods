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
// Local storage fits both constructors. Only the active prefix belongs to a native row.
inline constexpr size_t editStride(bool compact) { return compact ? 0x600 : 0x8a0; }
inline constexpr size_t rotationOffset(bool compact) { return compact ? 0x3cc : 0x5f4; }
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
    bool configure(Object object, int kind, float size, float x, float z, int tick, float heading=0, float elevation=0,
                   bool compact=false) {
        if (!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(size) || !std::isfinite(heading) || !std::isfinite(elevation) ||
            kind < 0 || kind >= 3 || size < 0.25f || size > 3.f || tick < 0) return false;
        const bool tree = object == Object::Tree;
        if (!shortString(8, tree ? "tree" : "rock")) return false;
        if (tree) {
            // The compact record borrows a terminated species name. Keep it alive across ticks.
            if (compact) put(0xb0, species[kind]);
            else if (!shortString(0xf8, species[kind])) return false;
        }
        put(0, tick);
        put<uint8_t>(0x28, tree ? 47 : 50);
        put(compact ? 0x280 : 0x448, tick > 0 ? tick : 1);
        put(compact ? 0x38 : 0x50, x);
        put(compact ? 0x3c : 0x54, z);
        // Both editor tools accept a world-space XYZW orientation. Rock edits
        // additionally carry the absolute center height and hull variant.
        const size_t rotation = rotationOffset(compact);
        put<uint8_t>(rotation + 16, 1);
        put(rotation, 0.f); put(rotation+4, std::sin(heading*0.5f));
        put(rotation+8, 0.f); put(rotation+12, std::cos(heading*0.5f));
        if (tree) put(compact ? 0xb8 : 0x118, size);
        else {
            put(compact ? 0x3c4 : 0x5ec, elevation);
            put(compact ? 0x3e8 : 0x610, boulderVariant);
            put(compact ? 0x28c : 0x454, 1.f);  // one rock per click
            put(compact ? 0x1b4 : 0x304, 0.25f); // clearance from existing boulders
            put(compact ? 0x40 : 0x58, 0.f);   // no scatter radius
            const size_t sink = compact ? 0x4c0 : 0x700;
            put(sink, 0.f); put(sink+4, 0.f);
            const size_t half = compact ? 0xa4 : 0xec;
            put(half, size); put(half+4, size); put(half+8, size);
        }
        return true;
    }
};
static_assert(sizeof(Operation) == 0x8a0);
}
