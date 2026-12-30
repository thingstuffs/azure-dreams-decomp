#include "common.h"
#include "engine/text.h"
#include "slus.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_part_command.h"

/* Encode the value's nibbles and fixed dimensions into a four-byte record. */
void glyph_id_to_rect(u32 glyph_id, SpritePartTextureRect *rect) {
    rect->u0 = (glyph_id & 0xF) << 3;
    rect->v0 = (glyph_id & 0xF0) - 0x20;
    rect->width = 8;
    rect->height = 16;
}

/* Convert the glyph rectangle to VRAM words horizontally and add the page origin (960, 256). */
void compute_glyph_vram_rectangle(s32 rect_id, RECT *vram_rect) {
    SpritePartTextureRect source_rect;

    glyph_id_to_rect(rect_id & 0xFF, &source_rect);
    vram_rect->x = (source_rect.u0 >> 2) + 960;
    vram_rect->y = source_rect.v0 + 256;
    vram_rect->w = source_rect.width >> 2;
    vram_rect->h = source_rect.height;
}
