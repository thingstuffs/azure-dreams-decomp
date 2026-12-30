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
    u16 origin_x;
    u16 tile;

    width = *src++;
    height = *src++;
    origin_x = *src++;
    y_offset = *src++;
    row = 0;
    dst_x -= origin_x;
    dst_y -= y_offset;
    row = 0;
    while ((row << 0x10) < (height << 0x10)) {
        col = 0;
        while (col < width) {
            tile = *src;
            if (tile != 0) {
                dst[((row + (s16) dst_y) << TOWN_GRID_SHIFT) + col + (s16) dst_x] = tile;
            }
            src++;
            col++;
        }
        row++;
    }
}
