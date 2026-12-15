// Offline only. The optional game input uses a read-only, non-executable mapping.
#include "../src/station.cpp"
#include <cassert>
#include "station_27397682.hpp"

namespace game { void SetOfflineGameImage(uintptr_t); }

namespace {
using namespace game::staging3;
int presses = 0;

void checkSelection(uintptr_t base) {
    game::SetOfflineGameImage(base);
    assert(dirtycore::matchesImage(base) && game::Known());
    const auto& b = game::B();
    assert(b.core_only && !strcmp(b.id, "2d4db417ddf2") && !strcmp(b.branch, "staging3"));
    assert(b.position_slot == 30 && b.ground == 0x39D0 && b.machines == 0x15240);
    assert(!game::Ready() && !game::FullRuntimeSupported() && !game::SupportsShopProfiles());
    assert(!game::Fn(b.catalogue) && !game::Fn(b.place_at));
    assert(game::ReadShopMembership(nullptr, nullptr, 0) == game::ShopBoardStatus::Unsupported);
}

void syntheticImage() {
    std::vector<unsigned char> data(imageSize);
    const auto base = reinterpret_cast<uintptr_t>(data.data());
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    dos->e_magic = IMAGE_DOS_SIGNATURE;
    dos->e_lfanew = 128;
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    nt->Signature = IMAGE_NT_SIGNATURE;
    nt->FileHeader.Machine = IMAGE_FILE_MACHINE_AMD64;
    nt->FileHeader.TimeDateStamp = timestamp;
    nt->FileHeader.NumberOfSections = 1;
    nt->FileHeader.SizeOfOptionalHeader = sizeof(IMAGE_OPTIONAL_HEADER64);
    nt->OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    nt->OptionalHeader.SizeOfImage = imageSize;
    auto section = IMAGE_FIRST_SECTION(nt);
    memcpy(section->Name, ".rdata", 6);
    section->VirtualAddress = 4096;
    section->Misc.VirtualSize = 4096;
    strcpy_s(reinterpret_cast<char*>(base + 4100), 64, profile.id);
    const game::Code* anchors[] = {&profile.place_at, &profile.ground_height, &profile.cell_at, &profile.discharge};
    for (auto a : anchors) memcpy(data.data() + a->rva, a->head, 16);
    checkSelection(base);
    auto reject = [&](auto& value) {
        value ^= 1;
        game::SetOfflineGameImage(base);
        assert(!game::Known());
        value ^= 1;
    };
    reject(nt->FileHeader.TimeDateStamp);
    reject(nt->OptionalHeader.SizeOfImage);
    reject(nt->FileHeader.Machine);
    reject(data[4100]);
    for (auto a : anchors) reject(data[a->rva]);
    checkSelection(base);
    assert(verifyCore({}, {}));
    assert(!station3::matchesLayout(base));
}

void checkSiteImage(uintptr_t base) {
    assert(site3::matches(base) && site3::importsMatch(base));
    const auto& b=game::B();
    assert(!game::Fn(b.cell_at));
    siteEnabled=true;
    assert(game::Ready() && !game::FullRuntimeSupported() && !game::SupportsShopProfiles());
    for(auto c:{&b.cell_at,&b.put_cell,&b.ground_height,&b.discharge})
        assert(game::Fn(*c)==base+c->rva);
    assert(!game::Fn(b.place_at) && !game::Fn(b.catalogue) && !game::Fn(b.spawn));
    siteEnabled=false;
    assert(!game::Ready());

    const uintptr_t site[]={b.cell_at.rva,b.put_cell.rva,b.ground_height.rva,b.discharge.rva,
        0x1ef89d,0x1b66e60,0x1f4130,0x1cf1b5,0x1cf20c,0x33d894,0x55e844,0x6fbea5,0x114c968};
    const uintptr_t drops[]={site3::parseFolders,0x45a576,0x45c7f0,0x543acb,0x543b08};
    std::vector<unsigned char> data(imageSize);
    memcpy(data.data(),reinterpret_cast<const void*>(base),4096);
    const auto imageCopy=uintptr_t(data.data());
    auto check=[&](auto& addresses,auto match){
        for(auto rva:addresses)memcpy(data.data()+rva,reinterpret_cast<const void*>(base+rva),32);
        assert(match(imageCopy));
        for(auto rva:addresses){
            data[rva]^=1;
            assert(!match(imageCopy));
            data[rva]^=1;
        }
    };
    check(site,site3::matches);
    check(drops,site3::importsMatch);
    puts("PASS solo site and live import entries, rejected altered code and unrelated calls");
}

void installedPair(const std::filesystem::path& folder) {
    const auto exe = folder / L"dirttown.exe", pack = folder / L"data.pack";
    HANDLE file = CreateFileW(exe.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(file != INVALID_HANDLE_VALUE);
    HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, nullptr);
    assert(mapping);
    auto view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
    assert(view);
    checkSelection(reinterpret_cast<uintptr_t>(view));
    assert(!verifyCore(exe, pack));
    stationTest::checkImage(reinterpret_cast<uintptr_t>(view));
    checkSiteImage(reinterpret_cast<uintptr_t>(view));
    assert(verifyCore(pack, pack));
    assert(verifyCore(exe, exe));
    assert(verifyCore(exe, {}));
    UnmapViewOfFile(view);
    CloseHandle(mapping);
    CloseHandle(file);
    puts("PASS 27397682 read-only game image, EXE and pack hashes, missing and mismatched files");
}

void checkServices() {
    dirtycore::candidate = true;
    auto api = DirtyLib_GetAPI(1);
    auto caps = DirtyLib_GetCapabilityAPI(1);
    assert(api && api->size == sizeof(*api) && !DirtyLib_GetAPI(2));
    assert(caps && caps->version == 1 && !DirtyLib_GetCapabilityAPI(2));
    DirtyCapability cap{sizeof(cap)};
    auto state = [&](uint32_t service) {
        assert(caps->query(service, &cap) && cap.service == service && cap.reason[0]);
        return cap.state;
    };
    assert(state(DIRTY_SERVICE_STATION) == DIRTY_CAP_STARTING && !cap.build);
    assert(api->menu("Test", "press", "Test", -1, [](int v){ presses += v; }));
    assert(!DirtyLib_GetActionAPI(1)->queue("Test", "press"));
    assert(api->offer("Test", "rover", "Test", 10, 1));
    assert(api->offerState("Test","rover")==1);
    service();
    assert(api->offerState("Test","rover")==1);
    assert(!api->axis("Test", "rover", "lift", 1));
    dirtycore::failure = "data.pack mismatch";
    runtimeadapter::initialize();
    assert(state(DIRTY_SERVICE_ACTIONS) == DIRTY_CAP_UNSUPPORTED && !cap.build);
    assert(!strcmp(cap.reason, dirtycore::failure));
    assert(!api->offer("Test", "rover", "Test", 10, 1) && !api->offerState("Test","rover"));
    assert(!api->price("Test","rover",99));
    assert(!DirtyLib_GetActionAPI(1)->queue("Test", "press"));
    dirtycore::failure = nullptr;
    assert(state(DIRTY_SERVICE_ACTIONS) == DIRTY_CAP_STARTING && cap.build == steamBuild);
    assert(!DirtyLib_GetActionAPI(1)->queue("Test", "press"));
    dirtyvehicles::messageThread = GetCurrentThreadId();
    for (uint32_t id = 1; id <= caps->lastService; ++id) {
        const bool ready = id == DIRTY_SERVICE_SETTINGS || id == DIRTY_SERVICE_TIMING || id == DIRTY_SERVICE_ACTIONS;
        assert(state(id) == (ready ? DIRTY_CAP_READY : DIRTY_CAP_UNSUPPORTED));
        assert(cap.build == 27397682 && cap.version == 1);
    }
    assert(!stationLayout && !nativeReady && !runningGearReady && !dirtyvehicles::staging && !drops::enabled());
    assert(!DirtyLib_RegisterTrailerOfferV1("Test", "rover", "Test", 10));
    assert(!api->offerState("Test", "rover") && !api->price("Test", "rover", 1));
    assert(!dirtyvehicles::siteReady() && !DirtyLib_GetVehicleAPI(1)->atSlot(0));
    assert(!DirtyLib_GetRuntimeAPI(1)->subscribe("Test", "tick", [](const DirtyRuntimeEvent*, void*){}, nullptr));
    DirtySimSpec spec{sizeof(spec), DSIM_PROFILE, 0, "Test", "rover", "Test", 10, nullptr};
    DirtySimPlan plan{sizeof(plan)};
    assert(DirtyLib_GetSimulationAPI(1)->plan(&spec, &plan) == DSIM_UNSUPPORTED);
    assert(plan.build == steamBuild && !plan.supported);
    assert(DirtyLib_GetSimulationAPI(1)->publish(&spec) == DSIM_UNSUPPORTED);
    assert(DirtyLib_GetActionAPI(1)->queue("Test", "press"));
    modactions::dispatch();
    assert(presses == 1);
    DirtyTiming meter{sizeof(meter)};
    assert(DirtyLib_GetDiagnosticsAPI(1)->timing(DPROF_MACHINE_STEP, &meter) == 1);
    service();
    stationLayout = &station97682;
    dirtyvehicles::messageThread = 0;
    assert(state(DIRTY_SERVICE_STATION)==DIRTY_CAP_STARTING);
    dirtyvehicles::messageThread = GetCurrentThreadId();
    for (uint32_t id = 1; id <= caps->lastService; ++id) {
        const bool ready = id == DIRTY_SERVICE_SETTINGS || id == DIRTY_SERVICE_TIMING ||
            id == DIRTY_SERVICE_ACTIONS || id == DIRTY_SERVICE_STATION;
        assert(state(id) == (ready ? DIRTY_CAP_READY : DIRTY_CAP_UNSUPPORTED) && cap.build == steamBuild);
    }
    assert(!api->axis("Test", "rover", "lift", 1));
    assert(DirtyLib_GetSimulationAPI(1)->publish(&spec) == DSIM_UNSUPPORTED);
    assert(!nativeReady && !dirtyvehicles::staging && !runningGearReady && !drops::enabled());
    stationTest::exercise(api);
    stationLayout = nullptr;
    dirtycore::candidate = false;
    assert(state(DIRTY_SERVICE_STATION) == DIRTY_CAP_UNSUPPORTED && !cap.build);
    stationLayout = &station45207;
    assert(state(DIRTY_SERVICE_STATION) == DIRTY_CAP_READY && cap.build == 27345207);
    assert(state(DIRTY_SERVICE_RUNNING_GEAR) == DIRTY_CAP_UNSUPPORTED);
    for (auto layout : {&station14317, &station90801, &station67753}) {
        stationLayout = layout;
        assert(state(DIRTY_SERVICE_STATION) == DIRTY_CAP_READY && cap.build == layout->build);
    }
    puts("PASS core selection, rejected images, all service states, action dispatch and previous station builds");
}
}

int wmain(int argc, wchar_t** argv) {
    syntheticImage();
    if (argc > 1 && *argv[1]) installedPair(argv[1]);
    checkServices();
}
