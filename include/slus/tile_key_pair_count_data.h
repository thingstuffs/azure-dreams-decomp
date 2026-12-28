#ifndef SLUS_TILE_KEY_PAIR_COUNT_DATA_H
#define SLUS_TILE_KEY_PAIR_COUNT_DATA_H

#include "common.h"

/* Resident signed halfword counter at 0x80080B04. */
extern s16 tile_key_pair_count;

/* One listed map tile; a zero tile_x ends the list. */
typedef struct TileCoordinateRecord {
    u8 tile_x;
    u8 tile_y;
    s16 fade_height;
} TileCoordinateRecord;

#endif
