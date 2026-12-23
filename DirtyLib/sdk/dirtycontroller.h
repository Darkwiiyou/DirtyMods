#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Optional Win64 extension, DirtyLib_GetControllerAPI(1). Call outside DllMain.
   All calls are thread-safe. Indices are XInput slots 0..3, not vehicle IDs. */
enum { DIRTY_PAD_COUNT=4, DIRTY_PAD_MAX_MS=1000 };
enum DirtyPadButton {
    DIRTY_PAD_UP=1, DIRTY_PAD_DOWN=2, DIRTY_PAD_LEFT=4, DIRTY_PAD_RIGHT=8,
    DIRTY_PAD_START=0x10, DIRTY_PAD_BACK=0x20, DIRTY_PAD_LS=0x40, DIRTY_PAD_RS=0x80,
    DIRTY_PAD_LB=0x100, DIRTY_PAD_RB=0x200, DIRTY_PAD_A=0x1000, DIRTY_PAD_B=0x2000,
    DIRTY_PAD_X=0x4000, DIRTY_PAD_Y=0x8000
};
typedef struct DirtyControllerState {
    uint32_t size, packet, buttons;
    /* Sticks use radial dead zones. Right and up are positive. Triggers are 0..1. */
    float leftX, leftY, rightX, rightY, leftTrigger, rightTrigger;
    int16_t rawLeftX, rawLeftY, rawRightX, rawRightY;
    uint8_t rawLeftTrigger, rawRightTrigger;
    uint8_t reserved[2];
} DirtyControllerState;

typedef struct DirtyControllerApi {
    uint32_t size, version;
    /* Set out->size. 1 = connected and focused, 0 = unavailable (neutral), -1 = invalid. */
    int (*read)(uint32_t slot, DirtyControllerState* out);
    /* Low/high motor strength 0..1, duration 1..1000 ms. Replaces this owner's
       pulse. 1 = accepted, 0 = unavailable, -1 = invalid, -2 = owner limit. */
    int (*rumble)(const char* owner, uint32_t slot, float low, float high, uint32_t ms);
    /* Cancel only this owner's pulse. Safe to repeat. */
    int (*stop)(const char* owner, uint32_t slot);
} DirtyControllerApi;
typedef const DirtyControllerApi* (*DirtyGetControllerApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
