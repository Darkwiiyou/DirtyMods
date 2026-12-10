#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { DMAT_OK=1,DMAT_UNAVAILABLE=0,DMAT_INVALID=-1,DMAT_STALE=-2,
       DMAT_DENSITY=-3,DMAT_COMMIT=-4,DMAT_IO=-5,DMAT_MAX_GRAINS=4096,DMAT_MAX_BOXES=64 };
typedef struct DirtyMaterialProperties {
    uint32_t size,id;
    uint64_t site;
    double kgPerM3,grainM3;
    uint32_t calibrationMatches; /* unique density field confirmed by >=3 reference rows */
} DirtyMaterialProperties;
typedef struct DirtyMaterialBox {double minX,minY,minZ,maxX,maxY,maxZ;} DirtyMaterialBox;
typedef struct DirtyLooseMaterial {
    float x,y,z;
    uint32_t material,state,index; /* index into this snapshot, never a native slot */
    double volumeM3,kgPerM3;
} DirtyLooseMaterial;
typedef int (*DirtyMaterialCommit)(void* context);
typedef struct DirtyMaterialApi {
    uint32_t size,version;
    int (*properties)(const char* name,DirtyMaterialProperties* out);
    /* Main-thread solo-site only. Copies up to capacity filtered grains. A new
       snapshot invalidates the previous one, including snapshots by other clients.
       Owned donor grains are excluded. No pointers into native storage escape. */
    int (*snapshot)(const char* owner,const DirtyMaterialBox* boxes,uint32_t boxCount,uint32_t materialMask,
                    DirtyLooseMaterial* out,uint32_t capacity,uint32_t* count,uint64_t* batch);
    /* Same simulation tick only. Validates every selected sample and tally,
       then calls commit once BEFORE native removal. Return 1 from commit only
       after durable preparation. Keep an interruption marker until this call
       succeeds. This is NOT an atomic transaction with the game's save file. */
    int (*consume)(const char* owner,uint64_t batch,const uint32_t* indices,uint32_t count,
                   DirtyMaterialCommit commit,void* context);
} DirtyMaterialApi;
typedef const DirtyMaterialApi* (*DirtyGetMaterialApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
