#include "../src/features/peer_protocol.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace mp;
int main() {
    assert(classify(true,0,0,0)==Role::Solo && authority(Role::Solo));
    assert(classify(true,1,0,0)==Role::Host && authority(Role::Host));
    assert(classify(true,1,1,3)==Role::Guest && !authority(Role::Guest));
    assert(classify(false,0,0,0)==Role::Unknown && classify(true,1,1,0)==Role::Unknown);
    assert(classify(true,1,0,2)==Role::Unknown && classify(true,0,1,1)==Role::Unknown);
    assert(classify(true,1,1,16)==Role::Unknown && classify(true,2,0,0)==Role::Unknown);
    assert(controls(Role::Solo,0,-1) && controls(Role::Guest,3,3) && controls(Role::Host,0,0));
    assert(!controls(Role::Guest,3,0) && !controls(Role::Host,0,3) && !controls(Role::Guest,3,-1));
    assert(!controls(Role::Unknown,0,0));
    constexpr auto build="b9b1e6c63227";
    constexpr uint64_t hostId=11, guestId=22;
    Peer host{guestId,100}, guest{hostId,200};
    auto toHost=[&](const Packet& p){ return host.receive(guestId,p,true,build,101); };
    auto toGuest=[&](const Packet& p){ return guest.receive(hostId,p,false,build,102); };
    assert(!toHost(guest.packet(Type::Hello,3,build)));
    assert(toGuest(host.packet(Type::Hello,0,build)));
    assert(toHost(guest.packet(Type::Hello,3,build)));
    assert(host.live(103) && guest.live(103));
    guest.pending={Kind::Tree,1,3,5,1,0};
    guest.sequence=1;
    auto ask=guest.packet(Type::Ask,3,build);
    assert(!toHost(ask));
    host.mask=Objects;
    assert(toGuest(host.packet(Type::Hello,0,build)));
    assert(guest.permits(Kind::Tree,104) && !guest.permits(Kind::Compact,104));
    assert(!host.receive(33,ask,true,build,101));
    assert(!host.receive(guestId,ask,true,"older-build",101));
    assert(!host.receive(guestId,ask,false,build,101));
    auto bad=ask; ++bad.echo; assert(!toHost(bad));
    bad=ask; ++bad.token; assert(!toHost(bad));
    bad=ask; ++bad.player; assert(!toHost(bad));
    bad=ask; bad.mask=All; assert(!toHost(bad));
    bad=ask; bad.request.kind=Kind::Compact; assert(!toHost(bad));
    bad=ask; bad.request.item=3; assert(!toHost(bad));
    bad=ask; bad.request.z=std::numeric_limits<double>::quiet_NaN(); assert(!toHost(bad));
    assert(toHost(ask) && host.actionable(105));
    assert(!toHost(ask));
    bad=ask; ++bad.sequence; assert(!toHost(bad));
    host.mask=0;
    assert(!host.actionable(106));
    assert(toGuest(host.packet(Type::Declined,0,build)));
    host.pending={}; host.mask=All;
    assert(!toHost(ask));
    guest.pending={Kind::Delivery,8,3,5,0,1};
    ++guest.sequence;
    assert(toHost(guest.packet(Type::Ask,3,build)));
    assert(toGuest(host.packet(Type::Accepted,0,build)));
    assert(!host.actionable(101+timeout));
    host.seen=101+lifetime;
    assert(!host.actionable(101+lifetime));
    assert(!valid({Kind::Delivery,9}) && !valid({Kind::Delivery,-1}));
    assert(valid({Kind::Compact,0,2,3,8}) && !valid({Kind::Restore,0,2,3,8.1f}));
    assert(valid({Kind::Boulder,0,2,3,0.25f}) && !valid({Kind::Boulder,0,2,3,0.24f}));
    assert(!valid({Kind(100),0,2,3,1}));
    puts("PASS multiplayer roles, simulation ownership, pairing, grants, review, replay, expiry and input bounds");
}
