#include "common.h"
#include "town/map.h"
#include "shared/game_work.h"

/* Copies a tile block into the 128-wide town grid, offset by the block's origin and skipping empty (zero) tiles. */
void blit_tile_block_with_origin(s32 dst_x, s32 dst_y, u16 *src, u16 *dst) {
    s16 col;
    s16 row;
    u16 height;
    s16 width;
    u16 y_offset;
    u16 offset_or_tile;

    width = *src++;
    height = *src++;
    offset_or_tile = *src++;
    y_offset = *src++;
    row = 0;
    dst_x -= offset_or_tile;
    dst_y -= y_offset;
    row = 0;
    while ((row << 0x10) < (height << 0x10)) {
        col = 0;
        while (col < width) {
            offset_or_tile = *src;
            if (offset_or_tile != 0) {
                dst[((row + (s16) dst_y) << TOWN_GRID_SHIFT) + col + (s16) dst_x] = offset_or_tile;
            }
            src++;
            col++;
        }
        row++;
    }
}
