#ifndef SLUS_TILE_KEY_PAIR_COUNT_DATA_H
#define SLUS_TILE_KEY_PAIR_COUNT_DATA_H

#include "common.h"

/* Resident signed halfword counter at 0x80080B04. */
extern s16 tile_key_pair_count;

/* One listed map tile; a zero tile_x ends the list. The list is the body of the node that build_visible_tile_quads
 * draws in the dungeon. */
typedef struct TileCoordinateRecord {
    u8 tile_x;
    u8 tile_y;
    s16 quad_z_or_skip; /* height at which the tile is drawn, or MESH_TILE_SKIP_HEIGHT */
} TileCoordinateRecord;

#endif
