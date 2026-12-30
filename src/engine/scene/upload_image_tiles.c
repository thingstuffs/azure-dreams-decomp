#include "common.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "engine/texture.h"
#include "sdk/libgpu.h"
#include "slus.h"

/* The palette follows the four 0x2000-byte blocks of an image. */
u16 *get_image_palette_address(SpriteSheetImage *image) {
    return image->palettes[0];
}

/* Uploads image tiles and palettes, updates the object's texture references, and returns the object. */
SpriteBundle *upload_image_tiles(SpriteBundle *bundle, s32 texture_page, s32 clut_id, s32 default_page_offset,
                                 SpriteSheetImage *image) {
    u16 page = texture_page;
    u16 *palette;

    upload_tile_image_blocks(image->pixels, page, 4);
    palette = get_image_palette_address(image);
    upload_vram_row_and_cache(palette, clut_id, 0x10, PALETTES_NOT_KEPT);
    DrawSync(GPU_SYNC_WAIT);
    set_palette_stp_bits(palette, 0x10, 0);
    upload_vram_row_and_cache(palette, clut_id - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS), 0x10, PALETTES_NOT_KEPT);
    relocate_sprite_metadata_pointers(bundle);
    offset_sprite_part_chains(&bundle->parts, page, clut_id, default_page_offset);
    return bundle;
}
