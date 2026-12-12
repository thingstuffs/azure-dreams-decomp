#include "engine/graphics/texture_decode.h"
#include "common.h"

#include "engine/sprite.h"
#include "engine/texture/sprite_part_list.h"

/* Builds a scaled tile header and passes it with the image data to decode_compressed_image_to_vram. */
void upload_tile_texture(SpritePackTile *tile, SpriteBundle *image, s32 data_offset)
{
    RECT tile_header;

    tile_header.w = (s16)((tile->width_minus_one + 1) >> 1);
    tile_header.h = (s16)(tile->height_minus_one + 1);
    tile_header.x = (s16)(((u32)tile->image_x >> 1) + ((tile->page_bits << 6) & 0x3C0));
    tile_header.y = (s16)(tile->image_y + ((tile->page_bits << 4) & 0x100));
    decode_compressed_image_to_vram(image->image_data + data_offset, &tile_header);
}
