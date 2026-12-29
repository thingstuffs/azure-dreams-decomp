#ifndef TOWN_MAP_FORWARD_SURFACE_QUERY_WITH_ARGUMENT_G01117_H
#define TOWN_MAP_FORWARD_SURFACE_QUERY_WITH_ARGUMENT_G01117_H
/* Forward surface query with argument. Shared declarations. */

#include "common.h"
#include "shared/position_views.h"
#include "shared/vector.h"
#include "town/map/surface_queries.h"
#include "dungeon/system/quad_turn.h"
#include "town/map.h"
#include "shared/game_work.h"

/* A ceiling of the map: a face seen from below (its normal has z > 0, and z grows downwards). The ceilings of a cell
 * stand back to back before its first LitMeshFace, and find_lowest_surface_within_range walks them backwards for the
 * one with the largest z that is at most 20 more than the point's (so it may be up to 20 units below the point). Bit 0
 * of flags: not tested; bit 7: the farthest one. */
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
