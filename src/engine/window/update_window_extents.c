#include "common.h"

#include "engine/window.h"

/* Update paired offsets and clamped extents from the input offset. */
void update_window_extents(DRAW_DESC *draw, s32 offset) {
    s16 signed_offset = offset;
    s32 input_offset = offset;

    draw->render.model->offset.vx = signed_offset;
    if (signed_offset >= 0x37) {
        draw->textured.origin.x = -0x38;
        draw->textured.size.width = 0x30;
    } else {
        draw->textured.origin.x = -input_offset - 2;
        draw->textured.size.width = input_offset - 6;
        if (draw->textured.size.width <= 0) {
            draw->textured.size.width = 1;
        }
    }

    if ((s16)input_offset < 0x36) {
        draw->textured.tex_x = -input_offset + 0x36;
    } else {
        draw->textured.tex_x = 0;
    }

    offset = -input_offset;
    draw->textured.texture_size.width = draw->textured.size.width;
    draw->gradient.origin.x = offset - 3;
    draw->gradient.size.width = input_offset + 6;
    if (draw->gradient.size.width <= 0) {
        draw->gradient.size.width = 1;
    }
    if ((s16)input_offset < 0x40) {
        draw->gradient.tex_x = offset + 0x40;
    } else {
        draw->gradient.tex_x = 0;
    }
    draw->gradient.texture_size.width = draw->gradient.size.width;
}
