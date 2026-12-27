#pragma once
#include "peer_protocol.h"
#include <windows.h>
#include <type_traits>

namespace mp {
// Win64 Steamworks flat API. Borrow the game's client and callback pump.
// Only the public SteamNetworkingMessage_t prefix is read. Release through Steam.
struct Channel {
    struct alignas(8) Identity { unsigned char bytes[136]; };
    struct Message { void* data; int32_t bytes; uint32_t connection; Identity peer; };
    static_assert(offsetof(Message,peer)==16);
    static constexpr int channel=0x44544d31;
    void* api{};
    uint64_t self{};
    int (*post)(void*,const Identity*,const void*,uint32_t,int,int){};
    int (*poll)(void*,int,Message**,int){};
    bool (*close)(void*,const Identity*,int){};
    void (*setId)(Identity*,uint64_t){};
    uint64_t (*getId)(const Identity*){};
    void (*release)(Message*){};

    bool connect() {
        if (api) return true;
        auto dll=GetModuleHandleW(L"steam_api64.dll");
        if (!dll) return false;
        auto bind=[dll](auto& dest,const char* name) {
            dest=reinterpret_cast<std::remove_reference_t<decltype(dest)>>(GetProcAddress(dll,name));
            return dest!=nullptr;
        };
        void *(*messages)(), *(*user)();
        uint64_t (*account)(void*);
        if (!bind(messages,"SteamAPI_SteamNetworkingMessages_SteamAPI_v002") ||
            !bind(user,"SteamAPI_SteamUser_v023") || !bind(account,"SteamAPI_ISteamUser_GetSteamID") ||
            !bind(post,"SteamAPI_ISteamNetworkingMessages_SendMessageToUser") ||
            !bind(poll,"SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel") ||
            !bind(close,"SteamAPI_ISteamNetworkingMessages_CloseChannelWithUser") ||
            !bind(setId,"SteamAPI_SteamNetworkingIdentity_SetSteamID64") ||
            !bind(getId,"SteamAPI_SteamNetworkingIdentity_GetSteamID64") ||
            !bind(release,"SteamAPI_SteamNetworkingMessage_t_Release")) return false;
        auto u=user();
        if (!u || !(self=account(u))) return false;
        api=messages();
        return api!=nullptr;
    }
    bool write(uint64_t id,const Packet& packet) {
        Identity peer{};
        setId(&peer,id);
        // Reliable, auto restart broken session. Both parties explicitly send.
        return post(api,&peer,&packet,sizeof packet,8|32,channel)==1;
    }
    void disconnect(uint64_t id) {
        if (!api || !id) return;
        Identity peer{};
        setId(&peer,id);
        close(api,&peer,channel);
    }
    template<class F> void read(F receive) {
        Message* batch[16]{};
        int count=poll(api,channel,batch,16);
        for (int i=0;i<count;++i) {
            Message* m=batch[i];
            if (!m) continue;
            if (m->data && m->bytes==sizeof(Packet)) {
                Packet packet;
                std::memcpy(&packet,m->data,sizeof packet);
                receive(getId(&m->peer),packet);
            }
            release(m);
        }
    }
};
}
