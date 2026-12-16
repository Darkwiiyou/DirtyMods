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

struct Alias { std::string id, family, owner, path; };
class Aliases {
    // A map node survives every subsequent insertion. Clients retain the ID
    // while constructing a machine, and a registered ID lives until shutdown.
    std::map<std::string, Alias, std::less<>> rows;
    // A declared profile must remain on the profile path even if a legacy
    // native client with the same item ID starts later.
    std::map<std::string, std::string, std::less<>> profiles;
    std::mutex lock;
    struct Creation { const Alias* alias; bool newPlacement; };
    static inline thread_local Creation creating{};
    static NativeString& storedVariant(void* placement) {
        return *reinterpret_cast<NativeString*>(static_cast<char*>(placement) + 0x150);
    }
    const Alias* find(const NativeString& s) {
        if (!s.data || !s.size || s.size > maxId) return nullptr;
        std::lock_guard guard(lock);
        auto it = rows.find(std::string_view(s.data, s.size));
        return it == rows.end() ? nullptr : &it->second;
    }
public:
    static constexpr size_t maxId = 64;
    const Alias* lookup(std::string_view id) {
        std::lock_guard guard(lock);
        auto it=rows.find(id);
        return it==rows.end()?nullptr:&it->second;
    }
    bool reserveProfile(const char* id,const char* owner) {
        std::lock_guard guard(lock);
        if(rows.count(id))return false;
        auto [it,added]=profiles.try_emplace(id,owner);
        return added || it->second==owner;
    }
    // Only a successful drop owns this ID. A failed shipment releases the claim.
    template<class Publish>
    bool publishProfile(const std::string& id,const std::string& owner,Publish publish) {
        std::lock_guard guard(lock);
        if(rows.count(id) || !profiles.try_emplace(id,owner).second) return false;
        try {
            if(publish()) return true;
        } catch(...) {profiles.erase(id); throw;}
        profiles.erase(id);
        return false;
    }
    bool belongsTo(const NativeString& item, std::string_view family) {
        auto alias = find(item);
        return alias && alias->family == family;
    }
    bool add(const char* id, const char* family, const std::string& owner = {}, const std::string& path = {}) {
        if (!id || !*id || std::strlen(id) > maxId || !family || !*family) return false;
        std::lock_guard guard(lock);
        if(profiles.count(id))return false;
        auto it = rows.find(id);
        if (it != rows.end())
            return it->second.family == family && it->second.owner == owner && it->second.path == path;
        rows.emplace(id, Alias{id, family, owner, path});
        return true;
    }
    const Alias* machine(std::string_view id) {
        std::lock_guard guard(lock);
        auto it = rows.find(id);
        return it == rows.end() || it->second.path.empty() ? nullptr : &it->second;
    }
    const char* variant(const char* family, void* placement, Assign assign, bool* newPlacement = nullptr) {
        if (newPlacement) *newPlacement = false;
        const Alias* alias = creating.alias;
        if (alias && alias->family == family) {
            if (placement) assign(storedVariant(placement), alias->id.c_str());
            if (newPlacement) *newPlacement = creating.newPlacement;
            return alias->id.c_str();
        }
        alias = placement ? find(storedVariant(placement)) : nullptr;
        return alias && alias->family == family ? alias->id.c_str() : nullptr;
    }
    void* spawn(void* result, void* site, Request* request, Factory original, Assign assign,
                bool restoring = false, const Alias** spawned = nullptr) {
        if (spawned) *spawned = nullptr;
        struct Scope {
            Creation& active;
            Creation previous;
            NativeString* restore{};
            Assign assign;
            ~Scope() {
                if (restore) assign(*restore, active.alias->id.c_str());
                active = previous;
            }
        } scope{creating, creating, nullptr, assign};
        creating = {};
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
        creating = {alias, !placement && !restoring};
        if (placement) assign(storedVariant(placement), alias->id.c_str());
        else {
            scope.restore = &item;
            if (spawned) *spawned = alias;
        }
        assign(item, alias->family.c_str());
        return original(result, site, request);
    }
};
}
