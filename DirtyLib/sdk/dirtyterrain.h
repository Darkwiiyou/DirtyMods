#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Obtain with GetProcAddress(DirtyLib.dll,"DirtyLib_GetTerrainAPI")(1).
   All operations are synchronous on the local solo site's game thread.
   Units are metres and cubic metres. Material IDs are valid for the current site. */
enum DirtyTerrainStatus {
    DTERR_OK=1, DTERR_UNAVAILABLE=0, DTERR_INVALID=-1, DTERR_STALE=-2,
    DTERR_LAYER=-3, DTERR_IO=-4, DTERR_ROLLBACK_FAILED=-5
};
enum { DTERR_MAX_EDITS=256 };
typedef struct DirtyTerrainGrid {
    uint64_t site;
    double origin_x, origin_z, cell_size;
    uint32_t width, depth;
} DirtyTerrainGrid;
typedef struct DirtyTerrainSample {
    uint64_t revision;
    double elevation;
    float depth[4];
    int32_t material[4]; /* -1 for an empty layer, bottom to top */
    int32_t top;         /* -1 for bare substrate */
    uint16_t packing;   /* normalized column packing, 0..65535 */
    uint16_t reserved;
} DirtyTerrainSample;
typedef struct DirtyTerrainEdit {
    uint32_t x,z;
    int32_t material;
    int32_t packing;    /* -1 preserves packing, 0..65535 sets it */
    double depth_delta; /* signed metres, absolute value <=1 per edit */
    uint64_t revision;  /* required sample revision; repeat it for multiple edits of the same column */
} DirtyTerrainEdit;
typedef struct DirtyTerrainApi {
    uint32_t size,version;
    int (*grid)(DirtyTerrainGrid* out);
    int (*material)(uint64_t site,const char* name,int32_t* id);
    int (*sample)(uint64_t site,uint32_t x,uint32_t z,DirtyTerrainSample* out);
    /* measured_m3[count] is signed, including clamping removal to available depth.
       Arrays and receipt must be valid for the call. Outputs valid only on success. */
    int (*apply)(uint64_t site,const DirtyTerrainEdit* edits,uint32_t count,double* measured_m3,uint64_t* receipt);
    /* Conditional undo; valid for the last eight committed batches in this site.
       Rejects touched cells/material ledgers that have since changed. */
    int (*undo)(uint64_t site,uint64_t receipt);
    int (*siteName)(uint64_t site,char* out,uint32_t capacity); /* TOML basename without extension */
} DirtyTerrainApi;
typedef const DirtyTerrainApi* (*DirtyGetTerrainApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
