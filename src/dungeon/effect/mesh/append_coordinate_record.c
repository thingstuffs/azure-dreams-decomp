#include "common.h"
#include "dungeon/effect/mesh.h"
#include "engine/effect.h"
#include "slus/owned_800448BC.h"

/* Append a new tile only if fewer than 64 are listed. Store its height for height-based fading or 0x8000 otherwise. */
void append_dungeon_see_through_tile(s32 x, s32 y, s32 height, s32 fade_with_height) {
    s32 has_room;
    s16 record_x;
    s16 record_y;
    TileCoordinateRecord *record;

    has_room = tile_key_pair_count < 64;
    record_x = x;
    record_y = y;
    if (has_room) {
        if (has_tile_coordinate_pair(record_x, record_y) == 0) {
            record = &tile_coordinate_records[tile_key_pair_count];
            record->tile_x = record_x;
            record->tile_y = record_y;
            if ((s16)fade_with_height != 0) {
                record->quad_z_or_skip = height;
            } else {
                record->quad_z_or_skip = MESH_TILE_SKIP_HEIGHT;
            }
            tile_key_pair_count++;
            record[1].tile_x = 0;
        }
    }
}
