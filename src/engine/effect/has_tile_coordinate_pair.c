#include "slus/owned_800448BC.h"

#include "engine/effect.h"

/* Searches a zero-terminated list for the two arguments truncated to 16-bit keys; returns 1 on a match. */
s32 has_tile_coordinate_pair(s32 first_value, s32 second_value) {
    u16 first_key = (u16)first_value;
    u16 second_key = (u16)second_value;
    TileCoordinateRecord *record = tile_coordinate_records;

    for (; record->tile_x != 0; record++) {
        if (record->tile_x == first_key && record->tile_y == second_key) {
            return 1;
        }
    }
    return 0;
}
TileCoordinateRecord * tile_coordinate_records = 0;
