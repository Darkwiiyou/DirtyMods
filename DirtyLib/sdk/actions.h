#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Optional UI bridge for existing DirtyApi::menu registrations.
   Strings are valid during the visit. State is -1 for a button or 0/1 for a
   saved switch. Queue by owner and key, never by row index. Success means
   accepted for dispatch on the game message thread. */
typedef void (*DirtyVisitAction)(void* context, const char* owner, const char* key,
                                 const char* label, int state);
typedef struct DirtyActionApi {
    uint32_t size, version;
    void (*visit)(DirtyVisitAction visitor, void* context);
    int (*queue)(const char* owner, const char* key);
} DirtyActionApi;
typedef const DirtyActionApi* (*DirtyGetActionApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
