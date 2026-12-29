#ifndef TOWN_MAP_MAP_CURSOR_INPUT_G00641_H
#define TOWN_MAP_MAP_CURSOR_INPUT_G00641_H
/* Map cursor input. */

#include "common.h"
#include "shared/runtime_dispatch.h"
#include "shared/game_work.h"

extern u8 town_map_selection_state[12];

extern u8 town_map_cursor_secondary_index;
extern u8 town_map_cursor_building_index;

#include "town/map.h"

/* Byte offsets in town_map_selection_state identify the origin and selected building. */
enum MapSelectionOffset {
    MAP_SELECTION_X = 0, /* Use the origin column to draw the building and position the player */
    MAP_SELECTION_Y = 1, /* Use the origin row to draw the building and position the player */
    MAP_SELECTION_BUILDING = 6, /* Store the building ID used to index town_map_variants and match the return lot */
};

/* Scene requests add a world coordinate offset to each tile origin. */
enum MapTileOffset {
    MAP_TILE_MIDPOINT = 0x20, /* Place the player halfway across a 64-unit tile on each axis */
};

#endif
