#ifndef TOWN_MAP_FORWARD_SURFACE_QUERY_WITH_ARGUMENT_G01117_H
#define TOWN_MAP_FORWARD_SURFACE_QUERY_WITH_ARGUMENT_G01117_H
/* Forward surface query with argument. Shared declarations. */

#include "common.h"
#include "shared/position_views.h"
#include "shared/vector.h"
#include "town/map/surface_queries.h"
#include "shared/game_work.h"

/* Coordinates, steps, counters and offsets for a two-by-two surface search. */
typedef struct MapSurfaceScan {
    /* 0x000 */ u16 start_column;
    /* 0x002 */ u16 start_row;
    /* 0x004 */ s32 x_step;
    /* 0x008 */ s32 y_step;
    /* 0x00C */ s32 inner_count;
    /* 0x010 */ s32 outer_count;
    /* 0x014 */ s32 inner_offset;
    /* 0x018 */ s32 outer_offset;
} MapSurfaceScan;

/* Candidate plane height, best accepted height and threshold. */
typedef struct MapSurfacePlaneRange {
    s32 candidate;
    s32 best;
    s32 threshold;
} MapSurfacePlaneRange;

/* Best eligible value, query bound and aligned base for one axis. */
typedef struct MapSurfaceSearchRange {
    /* 0x000 */ s32 best;
    /* 0x004 */ s32 bound;
    /* 0x008 */ s32 base;
} MapSurfaceSearchRange;

/* Search range and the column displacement added to each intersection. */
typedef struct MapSurfaceXSearch {
    MapSurfaceSearchRange range;
    u8 pad_0C[0x0C];
    u16 inner_offset;
} MapSurfaceXSearch;

/* Query coordinates, intersection result and bounds for an X-axis search. */
typedef struct MapSurfaceXQuery {
    s16 result;
    s16 y;
    s16 z;
    u8 pad_06[0x0E];
    MapSurfaceXSearch search;
    u8 pad_30[2];
    u16 base_y;
} MapSurfaceXQuery;

typedef struct MapSurfacePlaneScratch {
    TownMapVector *result;
    s16 cell_index; /* index of the map cell looked up */
    u8 pad_06[0x12];
    TownMapVector *planes;
    s16 x;
    s16 y;
    u8 pad20[4];
    MapSurfacePlaneRange plane_range;
    u8 pad30[0x1c];
    u16 base_x;
    u16 base_y;
    MapSurfaceScan scan;
    ScreenPoint16 quad[4];
} MapSurfacePlaneScratch;

struct ScratchQuad;

/* The height query walks these twelve-byte faces backwards immediately
 * before the indexed face. Bit 7 in edge_flags marks the last one. */
typedef struct TownHeightFace {
    u16 v0;
    u16 v2;
    u16 v4;
    u16 v6;
    u16 plane;
    u8 pad_0A;
    u8 edge_flags;
} TownHeightFace;

/* The Y and Z offsets of each corner from the X-intersection query point. */
typedef struct MapSurfaceYZOffset {
    s16 y;
    s16 z;
} MapSurfaceYZOffset;

typedef struct MapSurfaceXScratch {
    u8 pad00[4];
    s16 cell_index; /* index of the map cell looked up */
    u8 pad_06[0x12];
    TownMapVector *planes;
    MapSurfaceXQuery query;
    MapSurfaceScan scan;
    MapSurfaceYZOffset quad[4];
} MapSurfaceXScratch;

typedef struct MapSurfaceHeightScratch {
    u8 pad00[4];
    s16 cell_index; /* index of the map cell looked up */
    u8 pad_06[0x12];
    TownMapVector *planes;
    s16 query_x;
    s16 candidate_height;
    s16 query_z;
    u8 pad22[0x1A];
    MapSurfaceSearchRange height_range;
    u8 pad48[2];
    s16 cell_row_offset;
    s16 tile_query_x;
    u8 pad4E[2];
    MapSurfaceScan scan;
    s16 quad[8];
} MapSurfaceHeightScratch;

extern TownMapVector town_default_surface_plane;

/* Shared import declarations; data casts preserve each measured view. */
extern s32 town_map_column_extent;
extern s32 town_map_row_extent;
s32 check_scratch_quad_half_turn_gaps(void *scratch);

/* Functions defined in this file. */
s16 find_min_qualifying_plane_height_at(const IntVector3 *record, TownMapVector **plane_out);
s16 find_greatest_cell_intersection(s32, s32, s32);
s16 find_lowest_surface_height(s32, s32, s32);

#endif
