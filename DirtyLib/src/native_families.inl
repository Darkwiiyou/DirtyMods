#include "family_relay.h"
#include "../sdk/dirtyfamilies.h"
#include "native_family_dispatch.h"

namespace nativefamilies {
namespace {
Factory original{};
uintptr_t moduleBase{};
uintptr_t assignString{};
const StationLayout* familyBuild{};
struct SharedSpec { void* object; void* owner; };
using ReadSpec = void* (*)(void*, const NativeString*);
using FindSpec = SharedSpec* (*)(SharedSpec*, void*, SharedSpec*, const char*, void*, ReadSpec);
FindSpec originalLoaderSpec{};
using FindLoader = char* (*)(void*, void*);
FindLoader originalFindLoader{};
using FindBucketSpec = SharedSpec* (*)(SharedSpec*, void*, const NativeString*, SharedSpec*);
FindBucketSpec originalBucketSpec{};

// 27314317 creates a loader at the station without running the site's
// attachment pass. Keep the bucket in the same build and pin it once the
// game has registered the collision groups for both machines.
bool onStaging3(){ return familyBuild==&stationStaging3; }
bool previewSite(){return onStaging3() && (site3::staging4 || site3::staging5);}
bool countedSite(){return onStaging3() && stationStaging3.counted;}
void* loaderPool(void* site){
    if(countedSite())return site;
    return onStaging3()?*reinterpret_cast<void**>(static_cast<char*>(site)+site3::loaderPoolOffset):site;
}
struct LoaderDelivery {
    void* site{};
    void* placement{};
    char* loader{};
    void* bucket{};

    void create(char* machine) {
        if (!machine || !placement || loader || *reinterpret_cast<void**>(machine + (onStaging3() && site3::staging4?0x10c0:countedSite()?0x10a0:onStaging3()?0x1040:0x1028))) return;
        const auto& attachment = *reinterpret_cast<NativeString*>(static_cast<char*>(placement) + 0x130);
        // The internal "bucket" uses the loader's own spec. "large_bucket"
        // is the external item name and would read the stock model here.
        if (!attachment.data || std::string_view(attachment.data, attachment.size) != "bucket") return;
        loader = machine;
        bucket = reinterpret_cast<void* (*)(void*, void*)>(moduleBase + (onStaging3()?site3::bucketFactory:0xebf0a0))(site, loader);
    }

    void finish() {
        if (!placement) return;
        if (bucket && !*reinterpret_cast<void**>(loader + (onStaging3() && site3::staging4?0x10c0:countedSite()?0x10a0:onStaging3()?0x1040:0x1028))) {
            auto pin = reinterpret_cast<void (*)(void*, void*, void*)>(moduleBase + (onStaging3()?site3::pinBucket:0x338f10));
            pin(loader, static_cast<char*>(site) + (onStaging3()?game::staging3::profile.physics:0x4a20), bucket);
        }
        Log("Large loader delivery: %s", bucket && *reinterpret_cast<void**>(loader + (onStaging3() && site3::staging4?0x10c0:countedSite()?0x10a0:onStaging3()?0x1040:0x1028)) == bucket
            ? "loader bucket pinned" : "no starting bucket pinned");
        if (logFile) fflush(logFile);
    }
};
thread_local LoaderDelivery* delivery{};

char* findLoader(void* site, void* machine) {
    auto loader = originalFindLoader(site, machine);
    // The factory has named and positioned the loader. It has yet to take
    // the list of new bodies for the collision group.
    if (reinterpret_cast<uintptr_t>(_ReturnAddress()) == moduleBase + (onStaging3()?site3::findLoaderReturn:0xff94c4) &&
        delivery && loaderPool(delivery->site) == site && machine == loader)
        delivery->create(loader);
    return loader;
}

void assignKey(NativeString& dest, const char* text) {
    NativeString source{};
    source.data = const_cast<char*>(text);
    source.size = source.capacity = strlen(text);
    reinterpret_cast<void (*)(NativeString*, const NativeString*)>(moduleBase + assignString)(&dest, &source);
}

// The save reader builds a loader's own bucket as a separate named request.
// Its factory passes the site's stock spec at 0xebe2cb. Supply the matching
// loader's spec for that request only, leaving the shared cache alone.
thread_local SharedSpec* ownBucketSpec{};

SharedSpec* bucketOwner(void* site, Request* request) {
    if (!site || !request || request->placement || !request->item.data ||
        std::string_view(request->item.data, request->item.size) != "bucket") return nullptr;
    auto& name = *reinterpret_cast<NativeString*>(reinterpret_cast<char*>(request) + 0x38);
    constexpr std::string_view suffix = "_bucket";
    if (!name.data || name.size <= suffix.size()) return nullptr;
    std::string_view parent(name.data, name.size);
    if (parent.substr(parent.size() - suffix.size()) != suffix) return nullptr;
    parent.remove_suffix(suffix.size());

    auto roster = *reinterpret_cast<Vector<char*>*>(static_cast<char*>(site) + (familyBuild==&stationStaging3?game::staging3::profile.machines:0x15790));
    auto placements = *reinterpret_cast<Vector<NativeString*>*>(static_cast<char*>(site) + (familyBuild==&stationStaging3?game::staging3::profile.classes:0x157a8));
    if (!game::NormalizeArray(roster,countedSite(),8) || !game::NormalizeArray(placements,countedSite(),8) ||
        !roster.begin || !placements.begin || roster.end <= roster.begin ||
        placements.end <= placements.begin) return nullptr;
    const auto count = std::min(roster.end - roster.begin, placements.end - placements.begin);
    for (auto i = count; i-- > 0;) {
        auto machine = roster.begin[i];
        auto placement = placements.begin[i];
        if (!machine || !placement) continue;
        auto& label = *reinterpret_cast<NativeString*>(machine + 8);
        if (!label.data || std::string_view(label.data, label.size) != parent) continue;
        if (previewSite()) {
            char id[Aliases::maxId+1]{};
            if (game::Session()!=uintptr_t(site) || !game::MachineClass(i,id,sizeof id)) return nullptr;
            auto alias=aliases.lookup(id);
            if (!alias || alias->family!="large_loader") return nullptr;
        } else if (!aliases.belongsTo(*placement, "large_loader")) return nullptr;
        if (originalFindLoader(loaderPool(site), machine) != machine) return nullptr;
        auto spec = reinterpret_cast<SharedSpec*>(machine + (onStaging3() && site3::staging4?0x1230:countedSite()?0x1210:onStaging3()?0x11b0:0x10f0));
        return spec->object && spec->owner ? spec : nullptr;
    }
    return nullptr;
}

SharedSpec* findBucketSpec(SharedSpec* out, void* site, const NativeString* item, SharedSpec* fallback) {
    if (ownBucketSpec && reinterpret_cast<uintptr_t>(_ReturnAddress()) == moduleBase + (onStaging3()?site3::bucketSpecReturn:0xebe2d0)) {
        // "large_bucket" would force the stock spec even with a custom fallback.
        NativeString internal{};
        strcpy_s(internal.small, "bucket");
        internal.data = internal.small;
        internal.size = 6;
        return originalBucketSpec(out, site, &internal, ownBucketSpec);
    }
    return originalBucketSpec(out, site, item, fallback);
}

// Both writers copy the first string of the head placement (27314317 at
// 0x1033e3c, 27397682 at 0x1112000). The variant at +0x150 stays local.
void replaceSpawnItem(void* site, void* result, std::string_view expected, const char* saved) {
    // Staging4 class records can be shared. Their first word is a borrowed
    // ID, so assigning a NativeString here would overwrite adjacent fields.
    if (previewSite()) return;
    auto slots = *static_cast<Vector<size_t>*>(result);
    if (!game::NormalizeArray(slots,countedSite(),8) || !slots.begin || slots.begin >= slots.end) return;
    const auto head = *slots.begin;
    auto placements = *reinterpret_cast<Vector<NativeString*>*>(static_cast<char*>(site) + (familyBuild==&stationStaging3?game::staging3::profile.classes:0x157a8));
    if (!game::NormalizeArray(placements,countedSite(),8) || !placements.begin || placements.end <= placements.begin ||
        head >= size_t(placements.end - placements.begin)) return;
    auto key = placements.begin[head];
    if (key && key->data && std::string_view(key->data, key->size) == expected)
        assignKey(*key, saved);
}

void* spawn(void* result, void* site, Request* request) {
    // Save restoration also passes requests without a placement. Only the
    // station call creates a new tool. The save reader restores its own.
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    LoaderDelivery current{site};
    struct Restore {
        LoaderDelivery* previous;
        SharedSpec* bucket;
        ~Restore() { delivery = previous; ownBucketSpec = bucket; }
    } restore{delivery, ownBucketSpec};
    const bool ordering=onStaging3()?caller==moduleBase+site3::orderReturn:
        familyBuild==&station14317 && caller==moduleBase+0xffc9f7;
    delivery = ordering ? &current : nullptr;
    ownBucketSpec = (onStaging3() || familyBuild == &station14317) && originalBucketSpec ? bucketOwner(site, request) : nullptr;
    const bool restoring = familyBuild == &stationStaging3 ?
        (caller == moduleBase + site3::restoreHead || caller == moduleBase + site3::restoreTool) :
        familyBuild == &station14317 && (caller == moduleBase + 0x103948c || caller == moduleBase + 0x103973b);
    if (ownBucketSpec) {
        // Only the external ID passes the spawn check. Keep the child in
        // its parent's save group, as the delivery routine does at 0xebf62a.
        assignKey(request->item, "large_bucket");
        auto built = original(result, site, request);
        assignKey(request->item, "bucket");
        if (built) replaceSpawnItem(site, built, "large_bucket", "");
        return built;
    }
    const Alias* spawned = nullptr;
    auto built = aliases.spawn(result, site, request, original, assignKey, restoring, &spawned);
    current.finish();
    if ((familyBuild == &station14317 || familyBuild == &stationStaging3) && spawned && site && built)
        replaceSpawnItem(site, built, spawned->family, spawned->id.c_str());
    return built;
}
SharedSpec* findLoaderSpec(SharedSpec* out, void* site, SharedSpec* cache, const char* family,
                           void* placement, ReadSpec read) {
    bool fresh = false;
    const auto id = placement ? aliases.variant(family, placement, assignKey, &fresh) : nullptr;
    if (!id) return originalLoaderSpec(out, site, cache, family, placement, read);
    if (fresh && delivery && site == delivery->site) delivery->placement = placement;

    auto& name = *static_cast<NativeString*>(placement);
    const std::string previous(name.data ? name.data : "", name.size);

    // The native reader finds the first placement of a name and loads its spec.
    // Use this placement and a private slot so the stock cache and path stay intact.
    struct RestoreName {
        NativeString& name;
        const std::string& previous;
        ~RestoreName() { assignKey(name, previous.c_str()); }
    } restore{name, previous};
    assignKey(name, id);
    struct PrivateCache {
        SharedSpec spec{};
        ~PrivateCache() {
            if (spec.owner)
                reinterpret_cast<void (*)(void*)>(moduleBase + (onStaging3()?site3::releaseSpec:0x1b18110))(spec.owner);
        }
    } privateCache;
    return originalLoaderSpec(out, site, &privateCache.spec, id, placement, read);
}
template<class Fn, size_t N>
bool relay(uintptr_t rva, const unsigned char (&signature)[N], size_t copied, Fn callback, Fn& next) {
    return dirtyrelay::install(moduleBase,rva,signature,copied,callback,next);
}

bool install() {
    const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    const auto match = [&](const StationLayout& layout) {
        return nt->FileHeader.TimeDateStamp == layout.timestamp && nt->OptionalHeader.SizeOfImage == layout.imageSize;
    };
    uintptr_t factory;
    if (match(stationStaging3) && game::staging3::siteEnabled) {
        if(!site3::savesMatch(base)) return false;
        factory = site3::machineFactory;
        assignString = site3::assignStringEntry;
        familyBuild = &stationStaging3;
    } else if (match(station45207) && latestExecutable()) {
        factory = 0x1055a40;
        assignString = 0x1bc9fb0;
        familyBuild = &station45207;
    } else if (match(station14317) && staging14317Executable()) {
        factory = 0xff8d00;
        assignString = 0x1b61430;
        familyBuild = &station14317;
    } else if (match(station90801) && stationExecutable()) {
        factory = 0xfeb980;
        assignString = 0x1b4fa70;
        familyBuild = &station90801;
    } else if (match(station67753) && exactExecutable()) {
        factory = 0xfb1180;
        assignString = 0x1b0fc70;
        familyBuild = &station67753;
    } else {
        return false;
    }
    moduleBase = base;
    unsigned char signature[] = {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,
        0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x28,0x02,0x00,0x00};
    if(onStaging3() && site3::dec26){signature[15]=0x48;signature[16]=0x04;}
    else if(countedSite() && !site3::staging5)signature[15]=0x38;
    return relay(factory, signature, 8, spawn, original);
}

std::atomic<int> providerState{0};
bool ready() {
    // Do not cache a failed registration while the worker is still checking the game files.
    if (!dirtycore::awaitSite()) return false;
    static const bool installed = install();
    providerState=installed?1:-1;
    return installed;
}

// Delivery and loading try the seated profile first. A null result lets
// the game try its trailer factory with the same ID.
using ProfileFactory = void* (*)(void*, const NativeString*, void*, void*);
ProfileFactory originalProfile{};

bool hasTrailerSpec(void* site, const NativeString& id) {
    using ReadTrailers = SharedSpec* (*)(void*);
    const uintptr_t readTrailers = familyBuild == &stationStaging3 ? site3::trailerSpecs : familyBuild == &station45207 ? 0xf076d0 : 0xeab150;
    auto table = reinterpret_cast<ReadTrailers>(moduleBase + readTrailers)(site);
    if (!table || !table->object) return false;
    auto rows = *reinterpret_cast<const Vector<unsigned char>*>(
        static_cast<const unsigned char*>(table->object) + (countedSite()?0x380:0x370));
    const size_t stride = onStaging3() ? site3::trailerStride : 0x290;
    const size_t nameOffset = onStaging3() ? site3::trailerName : 0x50;
    if (!game::NormalizeArray(rows,countedSite(),stride) || !rows.begin || rows.end < rows.begin || rows.end > rows.capacity ||
        (rows.end - rows.begin) % stride) return false;
    for (auto row = rows.begin; row != rows.end; row += stride) {
        const auto& name = *reinterpret_cast<const NativeString*>(row + nameOffset);
        if (name.data && name.size == id.size && !memcmp(name.data, id.data, id.size)) return true;
    }
    return false;
}

bool useNativeTrailer(void* site, const NativeString* id) {
    if (!site || !id || !id->data || !id->size || id->size > 80) return false;
    {
        std::lock_guard guard(registryLock);
        auto it = listings.find(std::string(id->data, id->size));
        if (it == listings.end() || !it->second.trailer) return false;
    }
    return hasTrailerSpec(site, *id);
}

void* spawnProfile(void* site, const NativeString* id, void* name, void* placement) {
    if (useNativeTrailer(site, id)) return nullptr;
    return originalProfile(site, id, name, placement);
}

#ifndef DIRTYLIB_27397682
using ProfileFactoryWithContext = void* (*)(void*, const NativeString*, void*, void*, void*);
ProfileFactoryWithContext originalProfileWithContext{};

void* spawnProfileWithContext(void* site, const NativeString* id, void* name, void* placement, void* context) {
    if (useNativeTrailer(site, id)) return nullptr;
    return originalProfileWithContext(site, id, name, placement, context);
}
#endif

bool prepareTrailers() {
    const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->FileHeader.TimeDateStamp == stationStaging3.timestamp) {
        if(!ready() || familyBuild!=&stationStaging3)return false;
        constexpr unsigned char profile3[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,site3::profileStack,(site3::staging4 || site3::staging5)?0x03:0x02,0,0};
#ifdef DIRTYLIB_27397682
        static const bool active=relay(site3::profileFactory,profile3,8,spawnProfile,originalProfile);
#else
        static const bool active=site3::trailersMatch(base) &&
            relay(site3::profileFactory,profile3,8,spawnProfileWithContext,originalProfileWithContext);
#endif
        return active;
    }
    // Older builds only support station grouping.
    if (nt->FileHeader.TimeDateStamp != station14317.timestamp &&
        nt->FileHeader.TimeDateStamp != station45207.timestamp) return true;
    if (!ready() || (familyBuild != &station14317 && familyBuild != &station45207)) return false;
    unsigned char signature[] = {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,
        0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x28,0x02,0x00,0x00};
    const uintptr_t profile = familyBuild == &station45207 ? 0xd4c650 : 0xed4bf0;
    static const bool installed = relay(profile, signature, 8, spawnProfile, originalProfile);
    return installed;
}

bool loaderReady() {
    // 27345207 still lacks a verified bucket reader.
    if (!ready() || (!onStaging3() && familyBuild != &station14317)) return false;
    unsigned char signature[] = {0x41,0x57,0xb8,0xf8,0x13,0x00,0x00,0x41,0x56,
        0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53};
    constexpr unsigned char lookup[] = {0x56,0x53,0x48,0x83,0xec,0x28,0x48,0x89,0xce,0x48,0x8b,0x89,0xb8,0x1c,0x01,0};
    unsigned char bucket[] = {0x41,0x57,0xb8,0x28,0x14,0x00,0x00,0x41,0x56,
        0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53};
    if(onStaging3()){
#ifdef DIRTYLIB_27700264
        signature[3]=0x98; signature[4]=0x16;
        bucket[3]=0x38;
        constexpr unsigned char poolLookup[]={0x57,0x56,0x53,0x48,0x8b,0x81,0xc8,0xe5,0x00,0x00};
#elif defined(DIRTYLIB_27678834)
        signature[3]=0x68; signature[4]=0x16;
        bucket[3]=0x58;
        constexpr unsigned char poolLookup[]={0x57,0x56,0x53,0x48,0x8b,0x81,0xa0,0xe5,0x00,0x00};
#elif defined(DIRTYLIB_27634278)
        signature[3]=0x68; signature[4]=0x16;
        bucket[3]=0x48;
        constexpr unsigned char poolLookup[]={0x57,0x56,0x53,0x48,0x8b,0x81,0x20,0xe6,0x00,0x00};
#elif defined(DIRTYLIB_27601761)
        signature[3]=0x68; signature[4]=0x16;
        bucket[3]=0x48;
        constexpr unsigned char poolLookup[]={0x57,0x56,0x53,0x48,0x8b,0x81,0x58,0x03,0x01,0x00};
#elif defined(DIRTYLIB_27535554)
        bucket[3]=0x48;
        constexpr unsigned char poolLookup[]={0x57,0x56,0x53,0x48,0x8b,0x81,0xd8,0x1b,0x01,0x00};
#else
        constexpr unsigned char poolLookup[]={0x57,0x56,0x53,0x4c,0x8b,0x01,0x4c,0x8b,0x49,0x08,0x4d,0x29,0xc1};
#endif
        static const bool active =
#ifdef DIRTYLIB_27700264
            site3::bytes(moduleBase,0xf85621,"\xe8\x4a\x66\xca\xff") &&
            site3::bytes(moduleBase,0xc2bc70,"\x57\x56\x53\x48\x8b\x81\xc8\xe5\x00\x00") &&
            site3::bytes(moduleBase,0xe71e5a,"\xe8\x21\x90\xfc\xff") &&
            site3::bytes(moduleBase,0x3eb168,"\x4c\x39\x81\xa0\x10\x00\x00") &&
#elif defined(DIRTYLIB_27678834)
            site3::bytes(moduleBase,0x1039893,"\xe8\xf8\x8c\xc6\xff") &&
            site3::bytes(moduleBase,0xca2590,"\x57\x56\x53\x48\x8b\x81\xa0\xe5\x00\x00") &&
            site3::bytes(moduleBase,0xed621a,"\xe8\x81\xe2\xfe\xff") &&
            site3::bytes(moduleBase,0x3d1f88,"\x4c\x39\x81\xa0\x10\x00\x00") &&
#elif defined(DIRTYLIB_27634278)
            site3::bytes(moduleBase,0x103c612,"\xe8\xb9\xd7\xc5\xff") &&
            site3::bytes(moduleBase,0xc99dd0,"\x57\x56\x53\x48\x8b\x81\x20\xe6\x00\x00") &&
            site3::bytes(moduleBase,0xed32aa,"\xe8\x41\x76\xfe\xff") &&
            site3::bytes(moduleBase,0x3c8c28,"\x4c\x39\x81\xc0\x10\x00\x00") &&
#elif defined(DIRTYLIB_27601761)
            site3::bytes(moduleBase,0x1036e78,"\xe8\x73\x68\xc6\xff") &&
            site3::bytes(moduleBase,0xc9d6f0,"\x57\x56\x53\x48\x8b\x81\x58\x03\x01\x00") &&
            site3::bytes(moduleBase,0xf01baa,"\xe8\x61\x9a\xfd\xff") &&
            site3::bytes(moduleBase,0x3c2968,"\x4c\x39\x81\xc0\x10\x00\x00") &&
#elif defined(DIRTYLIB_27535554)
            site3::bytes(moduleBase,0x10b024f,"\xe8\x1c\xcd\xc5\xff") &&
            site3::bytes(moduleBase,0xd0cf70,"\x57\x56\x53\x48\x8b\x81\xd8\x1b\x01\x00") &&
            site3::bytes(moduleBase,0xf810aa,"\xe8\xd1\xbe\xfd\xff") &&
            site3::bytes(moduleBase,0x3b8e78,"\x4c\x39\x81\xa0\x10\x00\x00") &&
#elif defined(DIRTYLIB_27397682)
            site3::bytes(moduleBase,0x10dc5c3,"\xe8\x88\x55\xc4\xff") &&
            site3::bytes(moduleBase,0xd21b50,"\x48\x8b\x89\x70\x17\x01\x00\xe9\x54\xbf\xfe\xff") &&
            site3::bytes(moduleBase,0xf901ba,"\xe8\x51\xd8\xfe\xff") &&
            site3::bytes(moduleBase,0x383908,"\x4c\x39\x81\x40\x10\x00\x00") &&
#else
            site3::bytes(moduleBase,0x10f0fc3, "\xe8\xc8\x06\xc4\xff") &&
            site3::bytes(moduleBase,0xd31690, "\x48\x8b\x89\xd8\x18\x01\x00\xe9\x54\xbd\xfe\xff") &&
            site3::bytes(moduleBase,0xfa273a, "\xe8\x91\xe1\xfe\xff") &&
            site3::bytes(moduleBase,0x38d1c8, "\x4c\x39\x81\x40\x10\x00\x00") &&
#endif
            relay(site3::loaderSpec,signature,9,findLoaderSpec,originalLoaderSpec) &&
            relay(site3::findLoaderEntry,poolLookup,10,findLoader,originalFindLoader) &&
            relay(site3::bucketSpec,bucket,9,findBucketSpec,originalBucketSpec);
        return active;
    }
    static const bool installed = relay(0x19ff870, signature, 9, findLoaderSpec, originalLoaderSpec) &&
        relay(0xc5cf80, lookup, 9, findLoader, originalFindLoader) &&
        relay(0xeabe90, bucket, 9, findBucketSpec, originalBucketSpec);
    return installed;
}
#include "machine_specs.inl"
}
}
extern "C" __declspec(dllexport) int DirtyLib_RegisterTrailerOfferV1(const char* owner,const char* id,const char* text,float price) {
    // Early requests can queue before startup. The service installs the trailer
    // route once the game and both fingerprints have been checked.
    return (dirtycore::candidate || nativefamilies::prepareTrailers()) && registerListing(owner,id,text,price,1,true);
}
extern "C" __declspec(dllexport) int DirtyLib_RegisterNativeFamilyV1(const char* id, const char* family) {
    if (!identifier(id) || strlen(id) > nativefamilies::Aliases::maxId || !identifier(family) || !strcmp(id, family)) return 0;
    if (strcmp(family, "dozer") && strcmp(family, "hauler") && strcmp(family, "compactor") &&
        strcmp(family, "hooklift")) return 0;
    return nativefamilies::ready() &&
        !(nativefamilies::familyBuild == &station90801 && !strcmp(family,"hooklift")) &&
        nativefamilies::aliases.add(id, family);
}
extern "C" __declspec(dllexport) int DirtyLib_RegisterLargeLoaderV1(const char* id) {
    return identifier(id) && strlen(id) <= 12 && strcmp(id,"large_loader") &&
        nativefamilies::loaderReady() && nativefamilies::aliases.add(id, "large_loader");
}
extern "C" __declspec(dllexport) int DirtyLib_RegisterHaulerV1(const char* id) {
    using namespace nativefamilies;
    if (!validMachine(id, "hauler") || !ready() || (familyBuild != &station14317 && familyBuild != &stationStaging3) || !machineReady<Hauler>()) return 0;
    try {
        const auto path = machinePath(id);
        return !path.empty() && aliases.add(id, "hauler", {}, path);
    } catch (const std::exception&) { return 0; }
}
extern "C" __declspec(dllexport) int DirtyLib_RegisterMachineOfferV1(const char* owner, const char* id,
                                                                    const char* family, const char* text, float price) {
    using namespace nativefamilies;
    if (!identifier(owner) || !strcmp(owner,".") || !strcmp(owner,"..") || !validMachine(id, family) ||
        !text || strlen(text) > 1024 || !std::isfinite(price) || price < 0) return 0;
    try {
        const auto path = machinePath(id, owner);
        if (path.empty()) return 0;
        const bool available = !strcmp(family, "dozer") ? machineReady<Dozer>() :
            !strcmp(family, "hauler") ? machineReady<Hauler>() : machineReady<Compactor>();
        if (!available || !queueMachine(owner,id,family,text,price,path)) return 0;
        return familyBuild == &station67753 ? 2 : 1;
    } catch (const std::exception&) { return 0; }
}
extern "C" __declspec(dllexport) int DirtyLib_RequestDeliveryV1(const char* owner, const char* id) {
    using namespace nativefamilies;
    if (!identifier(owner) || !identifier(id) || !nativeReady || stationLayout != &station67753 ||
        dirtyvehicles::messageThread != GetCurrentThreadId()) return 0;
    const auto item = aliases.machine(id);
    if (!item || item->owner != owner || item->id.size() >= sizeof(NativeString::small)) return 0;
    dirtyvehicles::World world;
    if (!dirtyvehicles::currentWorld(world) || game::Seat() >= 0) return 0;
    NativeString key{};
    strcpy_s(key.small, id);
    key.data = key.small;
    key.size = item->id.size();
    using CanDeliver = const char* (*)(uintptr_t, int, const NativeString*);
    using Deliver = int (*)(uintptr_t, const NativeString*, void*, bool);
    auto can = reinterpret_cast<CanDeliver>(game::Fn(game::B().can_spawn));
    auto order = reinterpret_cast<Deliver>(game::Fn(game::B().creative_deliver));
    if (!can || !order || can(world.session, 0, &key)) return 0;
    return order(world.session, &key, nullptr, false) >= 0;
}
extern "C" __declspec(dllexport) const char* DirtyLib_NativeFamilyVariantV1(const char* family, void* placement) {
    return family ? nativefamilies::aliases.variant(family, placement, nativefamilies::assignKey) : nullptr;
}
