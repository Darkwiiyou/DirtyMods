int presses = 0;

void checkSelection(uintptr_t base) {
    game::SetOfflineGameImage(base);
    assert(dirtycore::matchesImage(base) && game::Known());
    const auto& b = game::B();
#if defined(DIRTYLIB_27601761) || defined(DIRTYLIB_27634278) || defined(DIRTYLIB_27678834) || defined(DIRTYLIB_27700264)
    assert(b.core_only && !strcmp(b.id, expectedRevision) && !strcmp(b.branch, site3::staging5 ? "staging5" : "staging4"));
    assert(b.position_slot == 31 && b.ground == (steamBuild == 27700264 ? 0x1bb8 : steamBuild == 27678834 ? 0x1b58 : steamBuild == 27634278 ? 0x1c48 : 0x3198) && b.machines == expectedMachines && b.material_stride == expectedStride);
#else
    assert(b.core_only && !strcmp(b.id, expectedRevision) && !strcmp(b.branch, "staging3"));
    assert(b.position_slot == 30 && b.ground == (b.counted_arrays?0x3978:0x39D0) && b.machines == expectedMachines && b.material_stride == expectedStride);
#endif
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
    check(siteChecks,site3::matches);
    assert(!site3::diagnosticsMatch(imageCopy));
    check(diagnosticsChecks,site3::diagnosticsMatch);
    assert(site3::diagnosticsMatch(base));
    assert(!site3::machineryMatch(imageCopy));
    check(machineryChecks,site3::machineryMatch);
    assert(site3::machineryMatch(base));
#if defined(DIRTYLIB_27678834) || defined(DIRTYLIB_27700264)
    constexpr uintptr_t gearChecks[]={site3::gearFinish,site3::gearAssemble,site3::gearFinishReturn-5,
                                      site3::dec26?0x1f9ee1:0x21a609,site3::gearAssembleReturn-5};
    assert(machineryadapter::profileGearMatches(base));
    check(gearChecks,machineryadapter::profileGearMatches);
    puts("PASS staging5 running gear entries and callers, rejected changed signatures");
#endif
    assert(!site3::transfersMatch(imageCopy));
    check(grainsChecks,site3::transfersMatch);
    assert(site3::transfersMatch(base));
    assert(*reinterpret_cast<const double*>(base+volume)==dirtymaterials::grainVolume);
    assert(!site3::poseMatch(imageCopy));
    check(poseChecks,site3::poseMatch);
    assert(site3::poseMatch(base));
    // A read-only image can retain its preferred base before relocation.
    const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    const auto method=*reinterpret_cast<const uintptr_t*>(base+site3::drawSlot);
    assert(method==base+site3::draw || method==nt->OptionalHeader.ImageBase+site3::draw);
#ifdef DIRTYLIB_27634278
    checkTipperImage(base,nt->OptionalHeader.ImageBase);
#endif
    assert(!site3::savesMatch(imageCopy));
    check(savesChecks,site3::savesMatch);
    assert(site3::savesMatch(base));
    check(dropsChecks,site3::importsMatch);
#ifndef DIRTYLIB_27397682
    check(trailerChecks,site3::trailersMatch);
    assert(site3::trailersMatch(base));
#endif

    // A pending edit defers the refresh without changing the cached revision.
    auto& revision=*reinterpret_cast<uint64_t*>(imageCopy+site3::controlsRevision);
    revision=7;
    static int refreshes=0;
    auto refresh=+[]{++refreshes;};
    drops::controlsPending=true;
    data[site3::unsavedBindings]=1;
    drops::refreshCabControls(imageCopy,refresh);
    assert(drops::controlsPending && !refreshes && revision==7);
    data[site3::unsavedBindings]=0;
    drops::refreshCabControls(imageCopy,refresh);
    assert(!drops::controlsPending && refreshes==1 && revision==UINT64_MAX);
    revision=8;
    drops::refreshCabControls(imageCopy,refresh);
    assert(refreshes==1 && revision==8);
    puts("PASS solo site, grain transfer, model pose, machinery, wheel diagnostics and live import entries, rejected altered code and unrelated calls");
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
    printf("PASS %u read-only game image, EXE and pack hashes, missing and mismatched files\n", steamBuild);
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
        const bool ready = id == DIRTY_SERVICE_SETTINGS || id == DIRTY_SERVICE_TIMING || id == DIRTY_SERVICE_ACTIONS ||
            (id==DIRTY_SERVICE_CONTROLLER && dirtycontroller::service().available());
        assert(state(id) == (ready ? DIRTY_CAP_READY : DIRTY_CAP_UNSUPPORTED));
        assert(cap.build == steamBuild && cap.version == 1);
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
    stationLayout = &stationStaging3;
    dirtyvehicles::messageThread = 0;
    assert(state(DIRTY_SERVICE_STATION)==DIRTY_CAP_STARTING);
    dirtyvehicles::messageThread = GetCurrentThreadId();
    for (uint32_t id = 1; id <= caps->lastService; ++id) {
        const bool ready = id == DIRTY_SERVICE_SETTINGS || id == DIRTY_SERVICE_TIMING ||
            id == DIRTY_SERVICE_ACTIONS || id == DIRTY_SERVICE_STATION ||
            (id==DIRTY_SERVICE_CONTROLLER && dirtycontroller::service().available());
        assert(state(id) == (ready ? DIRTY_CAP_READY : DIRTY_CAP_UNSUPPORTED) && cap.build == steamBuild);
    }
    assert(!api->axis("Test", "rover", "lift", 1));
    assert(DirtyLib_GetSimulationAPI(1)->publish(&spec) == DSIM_UNSUPPORTED);
    assert(!nativeReady && !dirtyvehicles::staging && !runningGearReady && !drops::enabled());
#if defined(DIRTYLIB_27535554) || defined(DIRTYLIB_27601761) || defined(DIRTYLIB_27634278) || defined(DIRTYLIB_27678834) || defined(DIRTYLIB_27700264)
    stationTest::countedService(api);
    stationLayout=&stationStaging3;
#endif
    saveTest::exercise();
    saveTest::serviceStatus();
    stationLayout=&stationStaging3;
    poseTest::exercise();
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
#ifndef DIRTYLIB_27397682
    if (!trailerTest::verify()) return 1;
#endif
    syntheticImage();
    if (argc > 1 && *argv[1]) installedPair(argv[1]);
    checkServices();
}
