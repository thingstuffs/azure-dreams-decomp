#include "common.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "engine/texture.h"
#include "sdk/libgpu.h"
#include "slus.h"

/* The palette follows the four 0x2000-byte blocks of an image. */
u16 *get_image_palette_address(SpriteSheetImage *image)
{
    return image->palettes[0];
}

/* Uploads image tiles and palettes, updates the object's texture references, and returns the object. */
SpriteBundle *upload_image_tiles(SpriteBundle *object, s32 texture_page, s32 clut_id, s32 alternate_page, SpriteSheetImage *image)
{
    u16 page = texture_page;
    u16 *palette;

    upload_tile_image_blocks(image->pixels, page, 4);
    palette = get_image_palette_address(image);
    upload_vram_row_and_cache(palette, clut_id, 0x10, PALETTES_NOT_KEPT);
    DrawSync(0);
    set_palette_stp_bits(palette, 0x10, 0);
    upload_vram_row_and_cache(palette, clut_id - CLUT_ROWS(2), 0x10, PALETTES_NOT_KEPT);
    relocate_sprite_metadata_pointers(object);
    offset_sprite_part_chains(&object->parts, page, clut_id, alternate_page);
    return object;
}
