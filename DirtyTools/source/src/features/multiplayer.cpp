#include "multiplayer.h"
#include "steam_channel.h"
#include "teleport.h"
#include "../feature.h"
#include "../menu.h"
#include "../ui.h"
#include <charconv>
#include <cstdio>
#include <array>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")

namespace mp {
namespace {
Channel steam;
std::array<Peer,15> peers;
Role current=Role::None;
uintptr_t session{};
long long site{};
int player=-1;
char inputId[24]{};
const char* notice="";
bool present(int slot) {
    size_t base{};
    const auto count=game::MachineCount();
    if (slot<1 || slot>15 || !game::Read(game::B().walker_base,base) ||
        base>=count || size_t(slot)>=count-base) return false;
    return game::Machine(base+slot) && game::Owner(base+slot)==slot;
}
void forget(Peer& peer) {
    steam.disconnect(peer.id);
    peer={};
}
void clear() {
    for (auto& p:peers) forget(p);
    inputId[0]=0;
    notice="";
}
bool sameSite() {
    int number=-1;
    return game::OnMainThread() && online(current) && role(&number)==current && player==number &&
        game::Session()==session && site==tp::SiteKey();
}
bool transmit(Peer& p,Type kind) {
    return steam.write(p.id,p.packet(kind,player,game::B().id));
}
void resolve(Peer& p,bool approve) {
    Request r=p.pending;
    if (approve) {
        double x0,z0,x1,z1;
        float y;
        if (!sameSite() || current!=Role::Host || !p.actionable(GetTickCount64()) || !present(p.player) ||
            !game::MapRect(x0,z0,x1,z1) || !(r.x>=x0 && r.x<x1 && r.z>=z0 && r.z<z1) ||
            !game::GroundHeight(r.x,r.z,y) || !std::isfinite(y)) {
            approve=false;
            notice="Expired request, absent player or invalid ground.";
        } else {
            const game::Vec3 ground{r.x,y,r.z};
            notice=permission(r.kind)==Terrain ? applyTerrain(r,ground) : applyCreative(r,ground);
        }
    }
    transmit(p,approve ? Type::Accepted : Type::Declined);
    p.pending={};
}
void pair() {
    uint64_t id=0;
    const char* end=inputId+std::strlen(inputId);
    auto result=std::from_chars(inputId,end,id);
    if (result.ec!=std::errc{} || result.ptr!=end || id==steam.self || (id>>32)!=0x1100001 || !uint32_t(id)) {
        notice="Enter the other player's 17-digit SteamID64."; return;
    }
    for (auto& p:peers) if (p.id==id) { notice="Already on your list."; return; }
    for (auto& p:peers) if (!p.id) {
        if (BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(&p.token),sizeof p.token,
                            BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0 || !p.token) {
            notice="Could not start a session."; return;
        }
        p.id=id;
        p.seen=GetTickCount64();
        inputId[0]=0;
        notice="Waiting for the other player to pair.";
        return;
    }
    notice="Player list full.";
}
void describe(const Request& r) {
    switch (r.kind) {
    case Kind::Restore: case Kind::Compact:
        ImGui::Text("%s all materials, radius %.1f m",r.kind==Kind::Restore?"Restore":"Compact",r.size); break;
    case Kind::Tree: ImGui::Text("Plant %s at %.2fx",creative::species[r.item],r.size); break;
    case Kind::Boulder: ImGui::Text("Boulder, %.2f m across",r.size*2); break;
    case Kind::Delivery: ImGui::Text("Free delivery of %s",creative::shopItems[r.item].label); break;
    default: return;
    }
    ImGui::Text("X %.2f   Z %.2f   Rotation %.1f deg",r.x,r.z,r.yaw*57.29578);
}
struct Multiplayer final : Feature {
    const char* Name() override { return "Multiplayer (experimental)"; }
    const char* Page() override { return "Multiplayer"; }
    int Order() override { return 150; }
    void Reset() override { clear(); }
    void Shutdown() override { clear(); }
    void Draw() override {
        ui::Sub(status());
        if (!sameSite()) { ui::Hint("Host or join a site to share tools."); return; }
        ui::Hint("Use a disposable site. Check both screens after each edit. Movement requires local simulation.");
        if (!steam.connect()) { ui::Warn("Steam messaging unavailable. Shared requests are off."); return; }
        const bool host=current==Role::Host;
        char mine[24];
        std::snprintf(mine,sizeof mine,"%llu",steam.self);
        ImGui::Text("You  %s  |  Player %d",mine,player);
        if (ImGui::Button("Copy my Steam ID")) ImGui::SetClipboardText(mine);
        ui::Hint("Both players must enter each other's Steam ID. Verify the account and player number together in this site.");
        if (host || !peers.front().id) {
            ImGui::InputText(host?"Guest ID":"Host ID",inputId,sizeof inputId,ImGuiInputTextFlags_CharsDecimal);
            if (ui::Button("Pair for this session")) pair();
        }
        if (host) ui::Hint("Grant request types below. Each change still needs your approval.");
        else ui::Hint("Once connected, pick a granted tool in Earthworks or Creative. Click once and wait for the host.");
        for (auto& p:peers) if (p.id) {
            ImGui::PushID(&p);
            ImGui::Separator();
            ImGui::Text("%llu",p.id);
            if (p.live(GetTickCount64())) {
                ImGui::Text("Connected  |  Player %d",p.player);
                for (unsigned bit:{Terrain,Objects,Shop}) {
                    bool on=(p.mask & bit)!=0;
                    ImGui::BeginDisabled(!host);
                    if (ImGui::Checkbox(bit==Terrain?"Compact / Restore":bit==Objects?"Trees / Boulders":"Shop deliveries",&on) && host) {
                        p.mask^=bit;
                        if (p.pending.kind!=Kind::None && !(permission(p.pending.kind)&p.mask)) resolve(p,false);
                        transmit(p,Type::Hello);
                    }
                    ImGui::EndDisabled();
                }
                if (p.pending.kind!=Kind::None) {
                    describe(p.pending);
                    if (host) {
                        if (ImGui::Button("Approve once")) resolve(p,true);
                        ImGui::SameLine();
                        if (ImGui::Button("Decline")) resolve(p,false);
                    } else ui::Dim("Waiting for host review");
                }
            } else ui::Dim("Waiting for matching build and player");
            if (ImGui::Button("Disconnect")) { forget(p); notice="Disconnected."; }
            ImGui::PopID();
        }
        if (*notice) ImGui::TextWrapped("%s",notice);
    }
};
REGISTER_FEATURE(Multiplayer);
}

const char* status() {
    switch (role()) {
    case Role::Solo: return "SOLO";
    case Role::Host: return "MULTIPLAYER HOST";
    case Role::Guest: return "MULTIPLAYER GUEST";
    case Role::Unknown: return "CHECKING SITE ROLE";
    default: return "NOT IN A SITE";
    }
}
long long editSite() {
    auto key=tp::SiteKey();
    return key || !online(role()) ? key : -static_cast<long long>(game::Session());
}
void update() {
    if (!game::OnMainThread()) return;
    int me=-1;
    Role next=role(&me);
    const auto key=online(next) ? tp::SiteKey() : 0;
    if (current!=next || me!=player || session!=game::Session() || site!=key) {
        clear();
        current=next; player=me; session=game::Session(); site=key;
    }
    if (!online(next) || !steam.api) return;
    const auto now=GetTickCount64();
    const bool host=current==Role::Host;
    bool active=false;
    for (auto& p:peers) if (p.id) {
        if ((!p.paired && now-p.seen>=60000) ||
            (p.paired && (!p.live(now) || (host && !present(p.player))))) {
            forget(p); notice="Connection or player lost. Pair again."; continue;
        }
        if (p.pending.kind!=Kind::None && now-p.pendingAt>=lifetime) {
            p.pending={}; notice="Request expired.";
        }
        if (!p.sent || now-p.sent>=1000) {
            if (!transmit(p,Type::Hello)) notice="Steam send failed. Check both accounts.";
            p.sent=now;
        }
        active=true;
    }
    if (!active) return;
    steam.read([&](uint64_t id,const Packet& packet) {
        for (auto& p:peers) if (p.id && p.id==id) {
            const bool prior=p.paired;
            if (host && !present(packet.player)) return;
            if (!p.receive(id,packet,host,game::B().id,now)) return;
            if (!prior) notice="Paired. Permissions are set by the host.";
            if (packet.type==Type::Ask) ui::Toast("New request in Game > Multiplayer");
            if (packet.type==Type::Accepted || packet.type==Type::Declined) {
                notice=packet.type==Type::Accepted ? "Host approved. Check the result together." : "Host declined the request.";
                ui::Toast("%s",notice);
            }
            return;
        }
    });
}
bool allowed(Kind kind) {
    return current==Role::Guest && sameSite() && peers.front().permits(kind,GetTickCount64());
}
const char* send(const Request& r) {
    auto& p=peers.front();
    if (!allowed(r.kind) || !valid(r)) return "Request unavailable. Check Game > Multiplayer.";
    if (p.pending.kind!=Kind::None) return "Wait for host review.";
    p.pending=r; p.pendingAt=GetTickCount64(); ++p.sequence;
    if (!transmit(p,Type::Ask)) { p.pending={}; return "Steam send failed."; }
    return "Sent for host review.";
}
}
