#pragma once
#include <stdint.h>

// Query from any thread. IDs are immutable and include the revision, e.g. xl_r2.
// Published means board, offer and matching shipment. It does not attest a purchase.
enum DirtyDropState {
    DIRTY_DROP_UNKNOWN=0, DIRTY_DROP_PENDING=1, DIRTY_DROP_PUBLISHED=2,
    DIRTY_DROP_REJECTED=3, DIRTY_DROP_RESTART=4
};
typedef struct DirtyDropReceipt {
    uint32_t size, state, revision;
    char owner[81], id[65], reason[160];
} DirtyDropReceipt;
typedef int (*DirtyDropStatusV1)(const char* id, DirtyDropReceipt* out);
