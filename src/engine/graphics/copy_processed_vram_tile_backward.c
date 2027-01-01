#include "common.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "sdk/libgpu.h"

#include "sdk/libgpu_types.h"

/* Reads a 16-color CLUT from VRAM, passes it through set_palette_stp_bits and uploads it two rows before, not kept in
 * the palette cache. */
s32 copy_processed_vram_tile_backward(s32 clut_id) {
    RECT rect;
    u16 palette[PALETTE_COLORS];

    rect.x = (clut_id & CLUT_COLUMN_MASK) << 4;
    rect.y = clut_id >> CLUT_Y_SHIFT;
    rect.w = PALETTE_COLORS;
    rect.h = 1;
    StoreImage(&rect, (u32 *)palette);
    DrawSync(GPU_SYNC_WAIT);
    set_palette_stp_bits(palette, 1, 0);
    upload_vram_row_and_cache(palette, clut_id - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS), 1, PALETTES_NOT_KEPT);
    return DrawSync(GPU_SYNC_WAIT);
}
