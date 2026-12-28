#ifndef DUNGEON_OVL_16B08_F6A8_H
#define DUNGEON_OVL_16B08_F6A8_H
#include "common.h"
#include "shared/scratchpad.h"
#include "sdk/libgte.h"
#include "shared/vector.h"
struct SVECTOR;

/* Coordinates, steps, counters and offsets for a two-by-two surface search. */
typedef struct MapSurfaceScan {
    /* 0x000 */ u16 start_x;
    /* 0x002 */ u16 start_y;
    /* 0x004 */ s32 x_step;
    /* 0x008 */ s32 y_step;
    /* 0x00C */ s32 inner_count;
    /* 0x010 */ s32 outer_count;
    /* 0x014 */ s32 inner_offset;
    /* 0x018 */ s32 outer_offset;
} MapSurfaceScan;

/* Best value found so far, the bound a value has to pass and the base the values are counted from. */
typedef struct MapSurfaceSearchRange {
    /* 0x000 */ s32 best;
    /* 0x004 */ s32 bound;
    /* 0x008 */ s32 base;
} MapSurfaceSearchRange;

/* Scratchpad work of the surface queries of the town map. Every query looks for one coordinate of a point: the height
 * over the ground planes, or the x or y where a wall plane is met. The corners are the two other coordinates of a face,
 * relative to the point. The searches for x and y keep their candidate in that coordinate of the point. */
typedef struct ScratchQuad {
    /* 0x000 */ struct SVECTOR *result; /* plane under the best height */
    /* 0x004 */ s16 cell_index; /* index of the map cell looked up */
    /* 0x006 */ u8 pad_06[0x12];
    /* 0x018 */ struct SVECTOR *planes;
    /* 0x01C */ s16 x;
    /* 0x01E */ s16 y;
    /* 0x020 */ s16 z;
    /* 0x022 */ u8 pad_22[2];
    /* 0x024 */ s32 plane_height; /* candidate of the height search over the ground planes */
    /* 0x028 */ s32 plane_best;
    /* 0x02C */ s32 plane_threshold;
    /* 0x030 */ MapSurfaceSearchRange x_range;
    /* 0x03C */ MapSurfaceSearchRange y_range;
    /* 0x048 */ u16 x_cell_offset; /* added to each X found: 0, or 64 toward the neighbour cell under test */
    /* 0x04A */ s16 y_cell_offset; /* added to each Y found: 0, or 64 toward the neighbour cell under test */
    /* 0x04C */ u16 base_x; /* the point within its cell (0 to 63), before the steps to the neighbour cells */
    /* 0x04E */ u16 base_y;
    /* 0x050 */ MapSurfaceScan scan;
    /* 0x06C */ DVECTOR corners[4];
    /* 0x07C */ ScratchQuadTurnOutput turn;
} ScratchQuad;
s32 check_scratch_quad_half_turn_gaps(ScratchQuad *scratch);
#endif
