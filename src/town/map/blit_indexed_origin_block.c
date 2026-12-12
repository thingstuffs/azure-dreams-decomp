#include "town/map/building_grid_g00638.h"
#include "town/map.h"
#include "town/map/building_display_data.h"

/* Blit an image at its origin-adjusted position into a 128-wide buffer, skipping zero pixels. */
void blit_indexed_tile_block_with_origin(s32 dst_x, s32 dst_y, s32 image_id, void *dst) {
    register s16 col;
    register s16 row;
    u16 *src;
    u16 height;
    u16 width;
    u16 value;
    u16 origin_y;

    src = town_tile_blocks_by_image[(s16)image_id];
    row = 0;
    width = *src++;
    height = *src++;
    value = *src++;
    origin_y = *src++;
    dst_x -= value;
    dst_y -= origin_y;
    while ((row << 0x10) < (height << 0x10)) {
        col = 0;
        while (col < (s16)width) {
            value = *src;
            if (value != 0) {
                ((u16 *)dst)[((row + (s16)dst_y) << 7) + col + (s16)dst_x] = value;
            }
            src++;
            col++;
        }
        row++;
    }
}
