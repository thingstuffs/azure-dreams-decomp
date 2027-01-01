#include "engine/graphics/texture_decode.h"
#include "common.h"

#include "engine/sprite.h"
#include "engine/texture/sprite_part_list.h"
#include "sdk/libgpu.h"

/* Builds a scaled tile header and passes it with the image data to decode_compressed_image_to_vram. */
void upload_tile_texture(SpritePackTile *tile, SpriteBundle *image, s32 data_offset) {
    RECT tile_header;

    tile_header.w = (tile->data.texture.width + 1) >> 1;
    tile_header.h = tile->data.texture.height + 1;
    tile_header.x = (tile->data.texture.u0 >> 1) + ((tile->tpage << 6) & TPAGE_VRAM_X_MASK);
    tile_header.y = tile->data.texture.v0 + ((tile->tpage << 4) & TPAGE_VRAM_Y_MASK);
    decode_compressed_image_to_vram(image->image_data + data_offset, &tile_header);
}
