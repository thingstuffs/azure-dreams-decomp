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

extern TownMapVector town_default_surface_plane;

/* Shared import declarations; data casts preserve each measured view. */
extern s32 town_map_column_extent;
extern s32 town_map_row_extent;

/* Functions defined in this file. */
s16 find_greatest_cell_intersection(s32, s32, s32);
s16 find_lowest_surface_height(s32, s32, s32);

#endif
