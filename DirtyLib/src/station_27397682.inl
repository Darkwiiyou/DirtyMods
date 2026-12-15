// This build keeps the game's format 2 board, ownership and delivery fees.
// Only explicit client registrations may add a catalogue entry or set a price.
namespace station3 {
constexpr size_t stockRows = 34;
static_assert(stockRows * sizeof(BoardRow) == 0x440 && offsetof(BoardRow, flags) == 24);
static_assert(offsetof(VehicleItem, mod) == 0x20 && offsetof(Offer, price) == 0x40);
static_assert(offsetof(ShipNode, key) == 0x20 && offsetof(ShipNode, delivery) == 0x40);

bool matchesLayout(uintptr_t base) {
    using namespace game::staging3;
    if (!base || !dirtycore::matchesImage(base)) return false;
    const auto match = [base](uintptr_t at, const auto& bytes) {
        return !memcmp(reinterpret_cast<const void*>(base + at), bytes, sizeof(bytes) - 1);
    };
    for (const auto* entry : {&profile.catalogue, &profile.ship_list, &profile.tree_insert})
        if (memcmp(reinterpret_cast<const void*>(base + entry->rva), entry->head, sizeof(entry->head)))
            return false;
    return match(station97682.board, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x58") &&
           match(station97682.items, "\x53\x48\x83\xec\x40\x0f\xb6\x05\xd4\x38\xbf\x01\x84\xc0\x74\x28") &&
           match(0x543aea, "\xe8\xb1\xa5\xf1\xff") &&          // Board calls the item registry.
           match(0x543b2c, "\x48\xc1\xf8\x05") &&              // 32-byte rows.
           match(0x543c5c, "\x48\x8d\xb8\x40\x04\x00\x00") && // Append after the stock rows.
           match(0x543c66, "\x49\x8b\x44\x24\x38\x49\x8b\x6c\x24\x30") &&
           match(0x543c90, "\x4c\x8b\x65\x60") &&              // Item definition.
           match(0x54404c, "\x88\x57\xf8\xc6\x47\xf9\x01") &&  // Category and enabled bytes.
           match(0x544083, "\x48\x83\xc5\x70") &&              // 112-byte items.
           match(0xe7400, "\x48\x83\xc3\x48") &&               // 72-byte offers.
           match(0x139863c, "\xc5\xb2\x5a\x4f\x40") &&         // Float price.
           match(0x13dd26a, "\x48\x8b\x58\x28\x4c\x8d\x60\x20") &&
           match(0x13da708, "\xb9\x58\x00\x00\x00") &&         // 88-byte shipment nodes.
           match(0x13da762, "\x41\x0f\x11\x47\x40") &&
           match(0x13daa0c, "\xe8\x2f\x92\x8d\x00") &&
           match(0x13daa1c, "\x48\x83\x40\x40\x01");
}

bool select(uintptr_t base) {
    if (dirtycore::failure || !allocate || !release || !matchesLayout(base)) return false;
    image = base;
    stationLayout = &station97682;
    return true;
}

// A reload can replace all three tables. Bind the offer to the mod ID.
// The game copies the mod and item IDs from the original registry at spawn.
const char* resolve(Listing& listing, BoardSpan board, Vector<VehicleItem> items, BoardRow*& target) {
    if (!board.rows || board.count < stockRows) return "waiting for the station board";
    const char* id = listing.id.c_str();
    for (size_t i = 0; i < board.count; ++i) {
        auto& row = board.rows[i];
        if (!row.id || strcmp(row.id, id)) continue;
        if (target) return "duplicate board ID";
        target = &row;
    }
    if (!target) return "waiting for vehicle on the native board";
    const unsigned category = target->flags & 0xff;
    if ((target->flags & 0xff00) != 0x100 || (category != 0 && category != 2))
        return "not an enabled vehicle or trailer";
    const VehicleItem* found = nullptr;
    for (auto item = items.begin; item != items.end; ++item) {
        if (!matches(item->id, id)) continue;
        if (found) return "duplicate profile ID";
        found = item;
    }
    if (target < board.rows + stockRows) {
        if (found || listing.trailer || !listing.profileMod.empty()) return "stock ID conflict";
        return nullptr;
    }
    if (!found || !found->definition || !found->mod.data || !found->mod.length || found->mod.length > 32)
        return "waiting for the profile definition";
    if (listing.profileMod.empty()) listing.profileMod.assign(found->mod.data, found->mod.length);
    if (!matches(found->mod, listing.profileMod.c_str())) return "item belongs to a different mod";
    if (category == 2 && !listing.trailer) return "trailer category conflict";
    return nullptr;
}

const char* prepare(Listing& listing, BoardSpan board, Vector<VehicleItem> items, BoardRow*& target,
                    Vector<Offer>* table, bool defer) {
    const char* problem = resolve(listing,board,items,target);
    // A live import owns one definition. Withdraw our offer if another
    // definition replaces it, even when both mod and item names still match.
    if (!problem && !drops::stillRegistered(listing.id))
        problem = "vehicle definition replaced, restart required";
    if (!validOffers(table)) return problem ? problem : "catalogue unavailable";
    Offer* existing = nullptr;
    for (auto row = table->begin; row != table->end; ++row) {
        if (!matches(row->id, listing.id.c_str())) continue;
        if (existing) return "duplicate offer ID";
        existing = row;
    }
    if (!existing || existing->tagline.data != listing.publishedTag) listing.publishedTag = nullptr;
    if (!existing) return problem;

    // A reload may remove a profile or bind the same ID to another mod.
    // Do not withdraw native offers or rows supplied by other publishers.
    if (problem && !defer && board.count >= stockRows && listing.publishedTag &&
        !rebuildOffers(table,listing,false,false,false,existing))
        return "cannot withdraw stale offer";
    if (!problem && listing.explicitPrice && existing->price != listing.appliedPrice)
        listing.pending = true;
    return problem;
}
}
