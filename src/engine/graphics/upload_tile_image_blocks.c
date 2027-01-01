#include "engine/graphics/upload_tile_image_blocks.h"

#include "engine/graphics.h"
#include "engine/texture/sprite_part_list.h"

#define IMAGE_PAGE_X_MASK 0x3C0
#define IMAGE_PAGE_Y_MASK 0x100

/* Uploads consecutive 0x2000-byte image blocks at offsets derived from the selected VRAM tile. */
void upload_tile_image_blocks(u32 *image, s32 tile_id, s32 num_blocks) {
    s32 block_index;
    u16 block_count = num_blocks;

    for (block_index = 0; block_index < block_count; block_index++) {
        RECT *rect = &image_block_upload_rect;
        u16 tile = tile_id;
        s32 x, y;

        x = (tile << 6) & IMAGE_PAGE_X_MASK;
        if ((block_index / IMAGE_BLOCKS_PER_COLUMN) != 0) {
            x += IMAGE_BLOCK_WIDTH;
        }
        image_block_upload_rect.x = x;
        y = (tile << 4) & IMAGE_PAGE_Y_MASK;
        if ((block_index & 1) != 0) {
            y += IMAGE_BLOCK_HEIGHT;
        }
        image_block_upload_rect.y = y;
        LoadImage(rect, image);
        image += IMAGE_BLOCK_WORDS;
    }
}
RECT image_block_upload_rect = { 0, 0, IMAGE_BLOCK_WIDTH, IMAGE_BLOCK_HEIGHT };
