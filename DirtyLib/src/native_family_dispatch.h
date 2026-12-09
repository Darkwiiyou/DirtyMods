#pragma once
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <string_view>

namespace nativefamilies {
struct NativeString {
    char* data;
    size_t size;
    union { char small[16]; size_t capacity; };
};
struct Request { void* placement; NativeString item; };
using Factory = void* (*)(void*, void*, Request*);
using Assign = void (*)(NativeString&, const char*);

struct Alias { std::string id, family; };
class Aliases {
    // A map node survives every subsequent insertion. Clients retain the ID
    // while constructing a machine, and a registered ID lives until shutdown.
    std::map<std::string, Alias, std::less<>> rows;
    std::mutex lock;
    static inline thread_local const Alias* creating{};
    static NativeString& storedVariant(void* placement) {
        return *reinterpret_cast<NativeString*>(static_cast<char*>(placement) + 0x150);
    }
    const Alias* find(const NativeString& s) {
        if (!s.data || !s.size || s.size > 64) return nullptr;
        std::lock_guard guard(lock);
        auto it = rows.find(std::string_view(s.data, s.size));
        return it == rows.end() ? nullptr : &it->second;
    }
public:
    bool add(const char* id, const char* family) {
        std::lock_guard guard(lock);
        auto it = rows.find(id);
        if (it != rows.end()) return it->second.family == family;
        rows.emplace(id, Alias{id, family});
        return true;
    }
    const char* variant(const char* family, void* placement, Assign assign) {
        const Alias* alias = creating;
        if (alias && alias->family == family) {
            if (placement) assign(storedVariant(placement), alias->id.c_str());
            return alias->id.c_str();
        }
        alias = placement ? find(storedVariant(placement)) : nullptr;
        return alias && alias->family == family ? alias->id.c_str() : nullptr;
    }
    void* spawn(void* result, void* site, Request* request, Factory original, Assign assign) {
        struct Scope {
            const Alias*& active;
            const Alias* previous;
            NativeString* restore{};
            Assign assign;
            ~Scope() {
                if (restore) assign(*restore, active->id.c_str());
                active = previous;
            }
        } scope{creating, creating, nullptr, assign};
        creating = nullptr;
        if (!request) return original(result, site, request);
        auto placement = request->placement;
        auto& item = placement ? *static_cast<NativeString*>(placement) : request->item;
        const Alias* alias = find(item);
        if (!alias && placement) {
            alias = find(storedVariant(placement));
            if (alias && item.size && (!item.data || std::string_view(item.data, item.size) != alias->family))
                alias = nullptr;
        }
        if (!alias) return original(result, site, request);
        creating = alias;
        if (placement) assign(storedVariant(placement), alias->id.c_str());
        else scope.restore = &item;
        assign(item, alias->family.c_str());
        return original(result, site, request);
    }
};
}
