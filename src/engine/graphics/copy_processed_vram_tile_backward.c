#include "common.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "sdk/libgpu.h"

#include "sdk/libgpu_types.h"

/* Reads a 16-color CLUT from VRAM, passes it through set_palette_stp_bits and uploads it two rows before, not kept in
 * the palette cache. */
s32 copy_processed_vram_tile_backward(s32 tile_index)
{
    RECT rect;
    u16 pixels[16];

    rect.x = (tile_index & 0x3F) << 4;
    rect.y = tile_index >> 6;
    rect.w = 0x10;
    rect.h = 1;
    StoreImage(&rect, (u32 *)pixels);
    DrawSync(0);
    set_palette_stp_bits(pixels, 1, 0);
    upload_vram_row_and_cache(pixels, tile_index - CLUT_ROWS(2), 1, PALETTES_NOT_KEPT);
    return DrawSync(0);
}
