#include "town/map/building_grid_g00638.h"
#include "town/map.h"
#include "town/map/building_display_data.h"

/* Copies the image's tile block into the 128-wide town grid, offset by the block's origin and skipping empty (zero)
 * tiles. */
void blit_indexed_tile_block_with_origin(s32 dst_x, s32 dst_y, s32 image_id, u16 *dst) {
    s16 col;
    s16 row;
    u16 *src;
    u16 height;
    s16 width;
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
        while (col < width) {
            value = *src;
            if (value != 0) {
                dst[((row + (s16)dst_y) << 7) + col + (s16)dst_x] = value;
            }
            src++;
            col++;
        }
        row++;
    }
}
