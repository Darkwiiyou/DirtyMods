#pragma once

// Resolve these optional exports from DirtyLib.dll after dirtyLib() succeeds.
// Register a dozer, hauler or compactor with an installed format-2 profile and
// mods/<owner>/override/machines/<item>.toml. ID limits are 12 for a hauler
// and 14 for a dozer or compactor. 0 rejects, 1 queues a station offer and
// 2 also allows a direct delivery action. Check DirtyApi::offerState separately.
// Repeated calls must agree on owner, ID, family, text and original price.
using DirtyRegisterMachineOfferV1 = int (*)(const char* owner, const char* item, const char* family,
                                           const char* description, float price);
// From a menu callback, on foot in a solo site on 27267753. Returns one
// for an accepted request. Delivery completion is a separate game event.
using DirtyRequestDeliveryV1 = int (*)(const char* owner, const char* item);

// Legacy client-owned specification reader. IDs up to 64 characters.
// Returns one for a matching repeat registration, zero for an unsupported build or conflict.
using DirtyRegisterNativeFamilyV1 = int (*)(const char* item, const char* family);
// In a family's reader this returns the stable item ID of the current delivery
// or a saved placement. A null result selects the ordinary stock reader.
using DirtyNativeFamilyVariantV1 = const char* (*)(const char* family, void* placement);

// Registers a custom hooklift specification and the initial carried body for
// a new delivery. Saved placements retain their own carried or empty state.
using DirtyRegisterHookliftV1 = int (*)(const char* id, const char* specPath, const char* defaultCarried);

// Build 27314317. The native large loader reads machines/<item>.toml.
using DirtyRegisterLargeLoaderV1 = int (*)(const char* item);
// Build 27314317. The native hauler reads machines/<item>.toml.
using DirtyRegisterHaulerV1 = int (*)(const char* item);
