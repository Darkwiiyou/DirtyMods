#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Build-independent copy of one visible node's world transform. A callback
   may set changed only on a drawn node. Data is valid for this draw only.
   On 27397682, 27427751 and 27535554 edit axes[0..2][0..2] and position[0..2]. Keep values finite. */
typedef struct DirtyModelPose {
    float axes[4][4];
    double position[4];
} DirtyModelPose;
typedef struct DirtyModelNode {
    DirtyModelPose pose;
    int32_t drawn, changed;
} DirtyModelNode;
typedef void (*DirtyModelPoseCallback)(DirtyModelNode* nodes, int32_t count,
    const DirtyModelPose* wheel_stations, int32_t wheel_count);
/* Optional companion export DirtyLib_ModelPoseOwner. The token identifies
   the machine during this callback on this thread. It returns zero outside
   callbacks. Compare tokens only. Never save one or use it as a vehicle handle. */
typedef uintptr_t (*DirtyModelPoseOwner)(void);
typedef int (*DirtyRegisterModelPose)(uint32_t abi, int32_t nodes, int32_t primitives,
    int32_t marker_index, const char* marker_name, DirtyModelPoseCallback callback);
/* Resolve DirtyLib_RegisterModelPose at runtime. ABI 1 accepts meshes with up
   to 512 nodes and matches node/primitive counts plus a named marker. */
#ifdef __cplusplus
}
#endif
