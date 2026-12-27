// This build keeps the game's format 2 board, ownership and delivery fees.
// Only explicit client registrations may add a catalogue entry or set a price.
namespace station3 {
constexpr size_t stockRows = 34;
static_assert(stockRows * sizeof(BoardRow) == 0x440 && offsetof(BoardRow, flags) == 24);
static_assert(offsetof(VehicleItem, mod) == 0x20 && offsetof(Offer, price) == 0x40);
static_assert(offsetof(ShipNode, key) == 0x20 && offsetof(ShipNode, delivery) == 0x40);

#ifdef DIRTYLIB_27700264
#include "station_27700264.inl"
#elif defined(DIRTYLIB_27678834)
#include "station_27678834.inl"
#elif defined(DIRTYLIB_27634278)
#include "station_27634278.inl"
#elif defined(DIRTYLIB_27601761)
#include "station_27601761.inl"
#elif defined(DIRTYLIB_27535554)
#include "station_27535554.inl"
#elif defined(DIRTYLIB_27397682)
#include "station_27397682.inl"
#else
#include "station_27427751.inl"
#endif

bool select(uintptr_t base) {
    if (dirtycore::failure || !allocate || !release || !matchesLayout(base)) return false;
    image = base;
    stationLayout = &stationStaging3;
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
