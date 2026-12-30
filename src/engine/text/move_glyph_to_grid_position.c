#include "common.h"

#include "engine/camera.h"
#include "engine/graphics.h"
#include "engine/text.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "slus/data.h"

#define GLYPH_GRID_SPACING_MASK 0xFF

/* Copies an image to a table-spaced VRAM position when its destination X is in range. */
void move_glyph_to_grid_position(u8 *image_code, s16 grid_x, s16 grid_y, s32 spacing, s16 base_x, s16 base_y,
                                 s32 unused_mode) {
    RECT rect;
    s32 dest_x;

    dest_x = base_x + grid_x * glyph_vram_column_steps[spacing & GLYPH_GRID_SPACING_MASK];
    if (dest_x >= 320 && dest_x <= 1023) {
        compute_glyph_vram_rectangle(map_fullwidth_character_to_glyph_byte(image_code[1] | (image_code[0] << 8)) & 0xFF,
                                     &rect);
        MoveImage(&rect, dest_x, base_y + grid_y * glyph_vram_row_steps[spacing & GLYPH_GRID_SPACING_MASK]);
    }
}
