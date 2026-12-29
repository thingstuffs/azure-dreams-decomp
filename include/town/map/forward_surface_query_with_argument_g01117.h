#ifndef TOWN_MAP_FORWARD_SURFACE_QUERY_WITH_ARGUMENT_G01117_H
#define TOWN_MAP_FORWARD_SURFACE_QUERY_WITH_ARGUMENT_G01117_H
/* Ceiling records, map bounds and plane data for the surface searches. */

#include "common.h"
#include "shared/position_views.h"
#include "shared/vector.h"
#include "town/map/surface_queries.h"
#include "dungeon/system/quad_turn.h"
#include "town/map.h"
#include "shared/game_work.h"

/* A map ceiling faces down, with normal z > 0 as z grows downward. Each cell's ceilings lie consecutively before
 * its first LitMeshFace. find_lowest_surface_within_range scans backward for the greatest z covering the point's x
 * and y, up to 20 units below the point. Flag bit 0 excludes a face from consideration. Bit 7 marks the last record
 * in the backward scan. */
typedef struct TownCeilingFace {
    u16 vertex_indices[4];
    u16 normal_index;
    u8 pad_0A;
    s8 flags;
} TownCeilingFace;

extern SVECTOR town_default_surface_plane;

extern s32 town_map_column_extent;
extern s32 town_map_row_extent;

s16 find_greatest_cell_intersection(s32, s32, s32);
s16 find_smallest_surface_y_across_tiles(s32, s32, s32);
s32 check_scratch_quad_half_turn_gaps(ScratchQuad *scratch);

#endif
