#include "common.h"
#include "engine/text.h"
#include "slus.h"
#include "sdk/libgpu_types.h"

/* Encode the value's nibbles and fixed dimensions into a four-byte record. */
void glyph_id_to_rect(u32 glyph_id, u8 *rect) {
    rect[0] = (glyph_id & 0xF) << 3;
    rect[1] = (glyph_id & 0xF0) - 0x20;
    rect[2] = 8;
    rect[3] = 0x10;
}

/* Converts the selected rectangle to VRAM coordinates and dimensions. */
void get_glyph_vram_rectangle(s32 rect_id, RECT *vram_rect)
{
    u8 source_rect[4];

    glyph_id_to_rect(rect_id & 0xFF, source_rect);
    vram_rect->x = (source_rect[0] >> 2) + 0x3C0;
    vram_rect->y = source_rect[1] + 0x100;
    vram_rect->w = source_rect[2] >> 2;
    vram_rect->h = source_rect[3];
}
