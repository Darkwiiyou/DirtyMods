void checkTipperImage(uintptr_t base,uintptr_t preferred) {
    namespace t=dirtytipper::layout;
    const uintptr_t relocated=t::matchesImage(base,base)?base:preferred;
    assert(t::matchesImage(base,relocated));
    auto& anchors=t::tipperMatchChecks;
    std::vector<unsigned char> copy(imageSize);
    auto at=uintptr_t(copy.data());
    memcpy(copy.data(),reinterpret_cast<void*>(base),4096);
    for(auto r:anchors)memcpy(copy.data()+r,reinterpret_cast<void*>(base+r),32);
    for(auto slot:t::slots)*reinterpret_cast<uintptr_t*>(at+slot.address)=at+slot.target;
    assert(t::matchesImage(at,at));
    auto reject=[&](uintptr_t r){
        copy[r]^=1;
        assert(!t::matchesImage(at,at));
        copy[r]^=1;
    };
    for(auto r:anchors)reject(r);
    for(auto slot:t::slots)reject(slot.address);
    auto verify=[&](auto& locations,auto match){
        assert(match(base));
        for(auto r:locations)memcpy(copy.data()+r,reinterpret_cast<void*>(base+r),16);
        assert(match(at));
        for(auto r:locations){
            copy[r]^=1;
            assert(!match(at));
            copy[r]^=1;
        }
    };
    verify(dirtyroad::layout::roadMatchChecks,dirtyroad::layout::roadMatch);
    verify(dirtypanel::layout::panelMatchChecks,dirtypanel::layout::panelMatch);
    puts("PASS vehicle panel, wheel assembly, steering, binding and drivetrain code checks");
    puts("PASS Tipper cradle, tailgate, physics, ownership and pose fields, rejected modified code and slots");
}
