#include "engine/graphics/texture_decode.h"
#include "common.h"

#include "engine/sprite.h"
#include "engine/texture/sprite_part_list.h"
#include "sdk/libgpu.h"

/* Builds a scaled tile header and passes it with the image data to decode_compressed_image_to_vram. */
void upload_tile_texture(SpritePackTile *tile, SpriteBundle *image, s32 data_offset) {
    RECT tile_header;

    tile_header.w = (tile->width_minus_one + 1) >> 1;
    tile_header.h = tile->height_minus_one + 1;
    tile_header.x = (tile->image_x >> 1) + ((tile->page_bits << 6) & TPAGE_VRAM_X_MASK);
    tile_header.y = tile->image_y + ((tile->page_bits << 4) & TPAGE_VRAM_Y_MASK);
    decode_compressed_image_to_vram(image->image_data + data_offset, &tile_header);
}
