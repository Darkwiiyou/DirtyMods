std::vector<std::string> discoverProfileVehicles(const BoardSpan& board, const Vector<VehicleItem>& items) {
    struct Match { unsigned items=0, boardRows=0; bool defined=false, vehicle=false; };
    std::map<std::string,Match> candidates;
    for(auto item=items.begin;item!=items.end;++item) {
        if(!item->id.length || item->id.length>80 || !identifier(item->id.data) ||
           item->id.length!=std::strlen(item->id.data)) continue;
        auto& candidate=candidates[item->id.data];
        ++candidate.items;
        candidate.defined=item->definition!=0;
    }
    for(size_t i=0;i<board.count;++i) {
        const auto& row=board.rows[i];
        if(!row.id) continue;
        auto candidate=candidates.find(row.id);
        if(candidate==candidates.end()) continue;
        ++candidate->second.boardRows;
        // Both reviewed builds mark imported vehicles with bit 8 and category 0.
        candidate->second.vehicle=(row.flags & 0x1ffu)==0x100u;
    }
    std::vector<std::string> ids;
    for(const auto& [id,match]:candidates)
        if(match.items==1 && match.boardRows==1 && match.defined && match.vehicle) ids.push_back(id);
    return ids;
}

int profilePrice(const wchar_t* section, const wchar_t* key, int fallback, const std::filesystem::path& ini) {
    wchar_t text[32]{};
    auto length=GetPrivateProfileStringW(section,key,L"",text,32,ini.c_str());
    if(!length || length>=31) return fallback;
    wchar_t* end=nullptr;
    auto value=std::wcstoll(text,&end,10);
    return end==text+length && value>=0 && value<=INT_MAX ? static_cast<int>(value) : fallback;
}

bool publishProfileOffers(const BoardSpan& board) {
    auto catalogue=reinterpret_cast<Vector<Offer>*(*)()>(image+stationLayout->catalogue)();
    if(!validOffers(catalogue)) return false;
    const auto ids=discoverProfileVehicles(board,profileItems());
    if(ids.empty()) return true;
    // A board entry is required to reconstruct a saved placement. Suppress only
    // the automatic catalogue offer, and keep the same-ID shipment intact.
    // Explicit clients, existing catalogue overrides and unrelated revisions
    // keep their own policies. Require both native definitions on this profile.
    auto saveOnly=[&](const std::string& id) {
        if(!stagingStation()) return false;
        const char* replacement=id=="lvsr_test_r1" ? "lvsr_road_r2" :
            (id=="xl_loader" || id=="xl_loader_r1") ? "xl_loader_r2" : nullptr;
        return replacement && !drops::records.count(replacement) && std::find(ids.begin(),ids.end(),replacement)!=ids.end();
    };
    // Called with registryLock held. Avoid filesystem work on unchanged scans.
    bool needsOffer=false;
    for(const auto& id:ids) {
        if(listings.count(id)) continue;
        auto row=findOffer(*catalogue,id.c_str());
        if(!row && saveOnly(id)) { addDelivery(id.c_str()); continue; }
        if(!row) { needsOffer=true; continue; }
        auto tag=automaticOfferTags.find(id);
        if(tag!=automaticOfferTags.end() && tag->second==row->tagline.data) addDelivery(id.c_str());
    }
    if(!needsOffer) return true;
    const auto ini=settingsFile();
    const auto defaultPrice=profilePrice(L"DirtyLib",L"DefaultStationPrice",100000,ini);
    const bool free=freeProfile();
    for(const auto& id:ids) {
        // Let existing catalogue entries keep their original prices and delivery rules.
        if(listings.count(id) || saveOnly(id) || findOffer(*catalogue,id.c_str())) continue;
        auto price=profilePrice(L"StationPrices",wide(id.c_str()).c_str(),defaultPrice,ini);
        Listing offer{"DirtyLib",id,"Installed vehicle mod.",static_cast<float>(price),true};
        if(!mergeOffer(catalogue,offer,free,true)) {
            Log("Profile station offer / %s: unable to add offer and matching shipment",id.c_str());
            continue;
        }
        Log("Profile station offer / %s: applied at %d",id.c_str(),free ? 0 : price);
    }
    if(logFile) fflush(logFile);
    return true;
}
