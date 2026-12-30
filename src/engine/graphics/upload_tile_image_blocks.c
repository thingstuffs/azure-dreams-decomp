#include "engine/graphics/upload_tile_image_blocks.h"

#include "engine/graphics.h"
#include "engine/texture/sprite_part_list.h"

enum { IMAGE_PAGE_X_MASK = 0x3C0 };
enum { IMAGE_PAGE_Y_MASK = 0x100 };

/* Uploads consecutive 0x2000-byte image blocks at offsets derived from the selected VRAM tile. */
void upload_tile_image_blocks(u32 *image, s32 tile_id, s32 num_blocks) {
    u32 *image_data;
    s32 block_index;
    s32 block_count;
    s32 tile;
    s32 tile_y_bits;
    RECT *rect;

    image_data = image;
    block_index = 0;
    block_count = num_blocks;
    if ((block_count & 0xFFFF) != 0) {
        s32 y;
        s32 x;

        rect = &image_block_upload_rect;
        tile = tile_id & 0xFFFF;
        tile_y_bits = tile << 4;
loop_0:
        x = (tile << 6) & IMAGE_PAGE_X_MASK;
        if ((block_index / IMAGE_BLOCKS_PER_COLUMN) != 0) {
            x += IMAGE_BLOCK_WIDTH;
        }
        image_block_upload_rect.x = x;
        y = tile_y_bits & IMAGE_PAGE_Y_MASK;
        if ((block_index & 1) != 0) {
            y += IMAGE_BLOCK_HEIGHT;
        }
        image_block_upload_rect.y = y;
        LoadImage(rect, image_data);
        block_index += 1;
        image_data += IMAGE_BLOCK_WORDS;
        if (block_index < (block_count & 0xFFFF))
            goto loop_0;
    }
}
RECT image_block_upload_rect = {0, 0, IMAGE_BLOCK_WIDTH, IMAGE_BLOCK_HEIGHT};
