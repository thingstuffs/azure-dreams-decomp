#include "slus/owned_800448BC.h"

#include "engine/effect.h"

/* Searches a zero-terminated list for the two arguments truncated to 16-bit keys; returns 1 on a match. */
s16 has_tile_coordinate_pair(u16 tile_x, u16 tile_y) {
    u16 match_x = tile_x;
    u16 match_y = tile_y;
    TileCoordinateRecord *record = tile_coordinate_records;

    for (; record->tile_x != 0; record++) {
        if (record->tile_x == match_x && record->tile_y == match_y) {
            return 1;
        }
    }
    return 0;
}
TileCoordinateRecord * tile_coordinate_records = NULL;
