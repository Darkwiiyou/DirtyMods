#pragma once
#include "session_policy.h"
#include "creative_schedule.h"
#include <iterator>

namespace mp {
enum Permission : uint32_t { Terrain=1, Objects=2, Shop=4, All=7 };
inline unsigned permission(Kind k) {
    switch (k) {
    case Kind::Restore: case Kind::Compact: return Terrain;
    case Kind::Tree: case Kind::Boulder: return Objects;
    case Kind::Delivery: return Shop;
    default: return 0;
    }
}
inline bool valid(const Request& r) {
    if (!std::isfinite(r.x) || !std::isfinite(r.z) || !std::isfinite(r.yaw) ||
        !std::isfinite(r.size) || std::abs(r.yaw)>6.284f) return false;
    switch (r.kind) {
    case Kind::Restore: case Kind::Compact: return !r.item && r.size>=1 && r.size<=8;
    case Kind::Tree: return r.item>=0 && r.item<std::size(creative::species) && r.size>=0.5f && r.size<=2;
    case Kind::Boulder: return !r.item && r.size>=0.25f && r.size<=3;
    case Kind::Delivery: return r.item>=0 && r.item<std::size(creative::shopItems) && r.size==0;
    default: return false;
    }
}
enum class Type : uint32_t { Hello, Ask, Accepted, Declined };
struct Packet {
    uint32_t magic=0x31544d44, version=1;
    uint64_t token{},echo{},sequence{};
    int32_t player{};
    uint32_t mask{};
    Type type{};
    uint32_t reserved{};
    char build[16]{};
    Request request{};
};
static_assert(sizeof(Packet)==96);
constexpr uint64_t timeout=7500, lifetime=30000;
struct Peer {
    uint64_t id{},token{},remote{},seen{},sent{},sequence{},pendingAt{};
    int player=-1;
    unsigned mask{};
    Request pending{};
    bool paired=false;
    bool live(uint64_t now) const { return paired && now-seen<timeout; }
    bool permits(Kind k,uint64_t now) const { return live(now) && (mask & permission(k)); }
    bool actionable(uint64_t now) const {
        return permits(pending.kind,now) && now-pendingAt<lifetime && valid(pending);
    }
    Packet packet(Type type,int local,const char* build) const {
        Packet p{};
        p.type=type; p.player=local; p.mask=local ? 0 : mask;
        p.token=token; p.echo=remote; p.sequence=sequence;
        std::strncpy(p.build,build,sizeof(p.build)-1);
        if (type==Type::Ask) p.request=pending;
        return p;
    }
    // Steam supplies the sender ID. A slot number alone never authorizes a request.
    bool receive(uint64_t sender,const Packet& p,bool host,const char* build,uint64_t now) {
        if (!id || sender!=id || !token || !p.token || p.magic!=Packet{}.magic || p.version!=1 ||
            p.reserved || std::strncmp(p.build,build,sizeof p.build) || (p.mask & ~All) ||
            (host ? p.player<1 || p.player>15 || p.mask : p.player!=0)) return false;
        if (p.type==Type::Hello) {
            // A stale hello queued before connecting must not pin the peer to an old session.
            if (paired && (p.token!=remote || player!=p.player || !live(now))) return false;
            remote=p.token; player=p.player;
            if (p.echo!=token) return false;
            paired=true; seen=now;
            if (!host) mask=p.mask;
            return true;
        }
        if (!live(now) || p.token!=remote || p.echo!=token || player!=p.player) return false;
        if (host) {
            if (p.type!=Type::Ask || p.sequence<=sequence || pending.kind!=Kind::None ||
                !valid(p.request) || !permits(p.request.kind,now)) return false;
            pending=p.request; pendingAt=now; sequence=p.sequence;
        } else {
            if ((p.type!=Type::Accepted && p.type!=Type::Declined) ||
                p.sequence!=sequence || pending.kind==Kind::None) return false;
            pending={};
        }
        return true;
    }
};
}
