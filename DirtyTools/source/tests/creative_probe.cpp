// Disposable-game test DLL. The Python harness checks the executable digest
// before launching. Serialize our operations with the game's own TOML writer.
#include "../src/features/creative_schedule.h"
#include "../src/features/pipe_placement.h"
#include "../src/build.h"
#include <windows.h>
#include <cstdio>
#include <initializer_list>

namespace {
#include "../src/staging_27212622.h"
#include "../src/staging_27236198.h"
#include "../src/staging_27267753.h"
#include "../src/staging_27290801.h"
#include "../src/staging_27314317.h"
#include "../src/staging_27397682.h"
#include "../src/staging_27427751.h"
#include "../src/staging_27634278.h"
#include "../src/staging_27700264.h"
#include "../src/staging_27678834.h"
#include "../src/staging_27601761.h"
}

DWORD WINAPI probe(void*) {
    const auto image = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(image + dos->e_lfanew);
    const bool dec26 = nt->FileHeader.TimeDateStamp == 1798332739 && nt->OptionalHeader.SizeOfImage == 0x20b0000;
    const bool staging5 = nt->FileHeader.TimeDateStamp == 1798236208 && nt->OptionalHeader.SizeOfImage == 0x2235000;
    const bool dec23 = nt->FileHeader.TimeDateStamp == 1798058623 && nt->OptionalHeader.SizeOfImage == 0x224f000;
    const bool preview = dec26 || staging5 || dec23 || nt->FileHeader.TimeDateStamp == 1797955046 && nt->OptionalHeader.SizeOfImage == 0x2227000;
    const bool updated = nt->FileHeader.TimeDateStamp == 1797379799 && nt->OptionalHeader.SizeOfImage == 0x22E9000;
    const bool staging3 = updated || nt->FileHeader.TimeDateStamp == 1797296088 && nt->OptionalHeader.SizeOfImage == 0x22C2000;
    const bool latest = nt->FileHeader.TimeDateStamp == 1796986490 && nt->OptionalHeader.SizeOfImage == 0x2184000;
    const bool current = nt->FileHeader.TimeDateStamp == 1796913938 && nt->OptionalHeader.SizeOfImage == 0x2173000;
    if (!preview && !staging3 && !latest && !current && (nt->FileHeader.TimeDateStamp != 1796746653 || nt->OptionalHeader.SizeOfImage != 0x2116000))
        return 3;
    const auto& build = dec26 ? kStaging27700264 : staging5 ? kStaging27678834 : dec23 ? kStaging27634278 : preview ? kStaging27601761 : updated ? kStaging27427751 : staging3 ? kStaging27397682 : latest ? kStaging27314317 : current ? kStaging27290801 : kStaging27236198;
    if (preview || staging3) {
        for (auto entry : {&build.creative_init, &build.creative_destroy, &build.creative_append})
            if (memcmp(reinterpret_cast<void*>(image+entry->rva), entry->head, sizeof entry->head)) return 12;
        if (dec26) {
            if (memcmp(reinterpret_cast<void*>(image+0x78e3a0),"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xc8",16) ||
                memcmp(reinterpret_cast<void*>(image+0x4ffa90),"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x88",16) ||
                memcmp(reinterpret_cast<void*>(image+0x501970),"\x48\x83\xec\x48\xc5\xf8\x11\x34\x24",9) ||
                memcmp(reinterpret_cast<void*>(image+0x1b24c60),"\xe9\xcb\x01\xd8\xff",5)) return 13;
        } else if (staging5) {
            if (memcmp(reinterpret_cast<void*>(image+0x78cb40),"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8",16) ||
                memcmp(reinterpret_cast<void*>(image+0x4e7770),"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xd8",16) ||
                memcmp(reinterpret_cast<void*>(image+0x4f0900),"\x48\x83\xec\x48\xc5\xf8\x11\x34\x24",9) ||
                memcmp(reinterpret_cast<void*>(image+0x1c802f0),"\xe9\xab\xc3\xcf\xff",5)) return 13;
        } else if (dec23) {
            if (memcmp(reinterpret_cast<void*>(image+0x775980),"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8",16) ||
                memcmp(reinterpret_cast<void*>(image+0x4dcdf0),"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xd8",16) ||
                memcmp(reinterpret_cast<void*>(image+0x4e5f80),"\x48\x83\xec\x48\xc5\xf8\x11\x34\x24",9) ||
                memcmp(reinterpret_cast<void*>(image+0x1c97450),"\xe9\x8b\x81\xce\xff",5)) return 13;
        } else         if (preview) {
            if (memcmp(reinterpret_cast<void*>(image+0x76dec0),"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8",16) ||
                memcmp(reinterpret_cast<void*>(image+0x4d68b0),"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xd8",16) ||
                memcmp(reinterpret_cast<void*>(image+0x4dfa40),"\x48\x83\xec\x48\xc5\xf8\x11\x34\x24",9) ||
                memcmp(reinterpret_cast<void*>(image+0x1c73d90),"\xe9\x0b\x98\xce\xff",5)) return 13;
        } else if (memcmp(reinterpret_cast<void*>(image+(updated ? 0x775ec0 : 0x768680)), "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x38",16) ||
            memcmp(reinterpret_cast<void*>(image+(updated ? 0x49be60 : 0x490320)), "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8",16) ||
            memcmp(reinterpret_cast<void*>(image+(updated ? 0x49e750 : 0x492c10)), "\x48\x83\xec\x48\xc5\xf8\x11\x34\x24",9) ||
            memcmp(reinterpret_cast<void*>(image+(updated ? 0x1ce59a0 : 0x1cc2aa0)), "\xe9\xdb\xff\xff\xff",5)) return 13;
    }
    using Init = void(*)(creative::Operation*);
    struct Text { char* data; size_t size; char storage[16]; };
    using Serialize = Text*(*)(Text*, const creative::Operation*);
    auto init = reinterpret_cast<Init>(image + build.creative_init.rva);
    auto destroy = reinterpret_cast<Init>(image + build.creative_destroy.rva);
    auto serialize = reinterpret_cast<Serialize>(image + (dec26 ? 0x78e3a0 : staging5 ? 0x78cb40 : dec23 ? 0x775980 : preview ? 0x76dec0 : updated ? 0x775ec0 : staging3 ? 0x768680 : latest ? 0x6d1ac0 : current ? 0x6ba980 : 0x650380));
    // All allocated output strings use the game's sized deallocator.
    auto release = reinterpret_cast<void(*)(void*,size_t)>(image + (dec26 ? 0x1b24c60 : staging5 ? 0x1c802f0 : dec23 ? 0x1c97450 : preview ? 0x1c73d90 : updated ? 0x1ce59a0 : staging3 ? 0x1cc2aa0 : latest ? 0x1ba5ae0 : current ? 0x1b95ce0 : 0x1b444e0));
    using Append = void(*)(creative::Schedule*,const creative::Operation*);
    auto append = reinterpret_cast<Append>(image + build.creative_append.rva);
    creative::Schedule rows{};
    FILE* out = nullptr;
    if (fopen_s(&out,"creative-rows.toml","wb") || !out) return 1;
    // Use the native end-eye locations as an independent check on the barrel axis.
    // The two "end eye" records sit directly above the rim centres.
    struct Eye {
        char prefix[16];
        float point[4];
        char middle[40];
        Text label, secondary;
        char tail[8];
    };
    static_assert(sizeof(Eye)==0x90 && offsetof(Eye,label)==0x48);
    struct Eyes { Eye *begin, *end, *capacity; };
    alignas(32) double spot[4]={8,20,-17,0};
    FILE* report=nullptr;
    if (fopen_s(&report,"creative-pipe.txt","w") || !report) return 10;
    for (auto size : placement::stockPipe) {
        Eyes eyes{};
        reinterpret_cast<void(*)(Eyes*,float,float)>(image+(dec26 ? 0x4ffa90 : staging5 ? 0x4e7770 : dec23 ? 0x4dcdf0 : preview ? 0x4d68b0 : updated ? 0x49be60 : staging3 ? 0x490320 : latest ? 0x41f3a0 : current ? 0x4108a0 : 0x3a7a60))(&eyes,size.bore,size.length);
        if (preview) {
            auto count = uintptr_t(eyes.end), capacity = uintptr_t(eyes.capacity);
            if (!eyes.begin || count > capacity || capacity > 1024) return 14;
            eyes.end = eyes.begin + count;
            eyes.capacity = eyes.begin + capacity;
        }
        for (float yaw : {0.f,0.6f,-0.8f,1.5707963f,3.1415926f}) {
            rocks::Pose native{};
            reinterpret_cast<void(*)(rocks::Pose*,const placement::PipeSize*,const double*,float)>(
                image+(dec26 ? 0x501970 : staging5 ? 0x4f0900 : dec23 ? 0x4e5f80 : preview ? 0x4dfa40 : updated ? 0x49e750 : staging3 ? 0x492c10 : latest ? 0x421be0 : current ? 0x4130e0 : 0x3aa2a0))(&native,&size,spot,yaw);
            auto preview=placement::upright({spot[0],spot[1]+size.radius()+0.01,spot[2]},yaw);
            int ends=0;
            for (auto eye=eyes.begin;eye!=eyes.end;++eye) {
                if (std::strcmp(eye->label.data,"end eye")) continue;
                // Use record order to choose the positive and negative ends.
                auto rim=placement::pipePoint(preview,(ends++ ? -0.5 : 0.5)*size.length);
                auto delta=native.worldVector(eye->point[0],eye->point[1],eye->point[2]);
                double error=std::hypot(native.origin[0]+delta.x-rim.x,native.origin[2]+delta.z-rim.z);
                fprintf(report,"%.3f %.6f %.9f\n",size.length,yaw,error);
            }
            if (ends!=2) return 11;
        }
        for (auto eye=eyes.begin;eye!=eyes.end;++eye) {
            for (auto str : {&eye->label,&eye->secondary})
                if (str->data!=str->storage) release(str->data,*reinterpret_cast<size_t*>(str->storage)+1);
        }
        release(eyes.begin,(eyes.capacity-eyes.begin)*sizeof(Eye));
    }
    fclose(report);
    for (int row = 0; row < 4; ++row) {
        creative::Operation op{};
        init(&op);
        auto object = row == 3 ? creative::Object::Rock : creative::Object::Tree;
        bool ok = op.configure(object,row%3,row==3 ? 1.25f : 2.0f,8.5f,-17.75f,creative::nextTick(498664),0,0,preview);
        if (!ok) { destroy(&op); fclose(out); return 2; }
        append(&rows,&op);
        destroy(&op);
        auto span = rows;
        const auto stride = creative::editStride(preview);
        if (!game::ArrayBounds(preview,span.begin,span.end,span.capacity,stride)) return 6;
        auto address=span.end-stride;
        if (!creative::ownsTail(span,address,stride)) return 6;
        auto queued = reinterpret_cast<const creative::Operation*>(address);
        int tick=0;
        std::memcpy(&tick,queued->data,sizeof(tick));
        if (tick!=498665 || *reinterpret_cast<const char* const*>(queued->data+8)!=reinterpret_cast<const char*>(queued->data+0x18)) return 7;
        Text line{};
        serialize(&line,queued);
        // The native encoder emits the fields after the tool name. Take the
        // key from the game dispatch table indexed by the operation's tool ID.
        auto id = std::to_integer<unsigned>(queued->data[0x28]);
        if (id >= 111) return 4;
        const char* key = *reinterpret_cast<const char* const*>(image + (dec26 ? 0x1d2e248 : staging5 ? 0x1e866e8 : dec23 ? 0x1e9fe88 : preview ? 0x1e789a8 : updated ? 0x1f387e8 : staging3 ? 0x1f13968 : latest ? 0x1de3388 : current ? 0x1dd1fe8 : 0x1d797c8) + 24*id);
        if (std::strcmp(key,reinterpret_cast<const char*>(queued->data+0x18))!=0) return 5;
        fprintf(out,"{ tool = \"%s\"",key);
        fwrite(line.data,1,line.size,out);
        fputs(" }\n",out);
        if(line.data != line.storage) {
            size_t capacity;
            std::memcpy(&capacity,line.storage,sizeof(capacity));
            release(line.data,capacity+1);
        }
        rows.end=preview ? 0 : address;
        destroy(reinterpret_cast<creative::Operation*>(address));
    }
    release(reinterpret_cast<void*>(rows.begin),preview ? rows.capacity*creative::editStride(true) : rows.capacity-rows.begin);
    // The stock purchase handler uses this board's category 3 for physical
    // materials. Verify both pipe IDs and all the individual attachments.
    struct Kind { const char* id; const char* title; const char* heading; unsigned char category, pad[7]; };
    struct Board { const Kind* kinds; size_t count; } board{};
    reinterpret_cast<void(*)(Board*)>(image+(dec26 ? 0x5b0b30 : staging5 ? 0x59d8b0 : dec23 ? 0x591cf0 : preview ? 0x58b7b0 : updated ? 0x5509f0 : staging3 ? 0x543ab0 : latest ? 0x4d1850 : current ? 0x4c2d50 : 0x459ce0))(&board);
    if (!board.kinds || board.count>1024) return 8;
    for (const auto& item : creative::shopItems) {
        const Kind* found=nullptr;
        for (size_t i=0;i<board.count;++i)
            if (std::strcmp(board.kinds[i].id,item.id)==0) found=&board.kinds[i];
        if (!found) return 9;
        fprintf(out,"# shop %s %u\n",item.id,found->category);
    }
    fclose(out);
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE dll,DWORD reason,void*) {
    if(reason==DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(dll);
        if(auto t=CreateThread(nullptr,0,probe,nullptr,0,nullptr)) CloseHandle(t);
    }
    return TRUE;
}
