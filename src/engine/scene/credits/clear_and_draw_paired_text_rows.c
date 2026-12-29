#include "common.h"
#include "engine/graphics.h"
#include "engine/text.h"
#include "sdk/libgpu.h"

#include "sdk/libgpu_types.h"

#include "engine/effect/cd_sequence.h"

/* Clears two 64x16 VRAM text regions and draws the two strings at the given row. */
void clear_and_draw_paired_text_rows(s16 row, CdCueSequenceFrame *frame) {
    RECT left_rect;
    RECT right_rect;

    left_rect.x = CUE_TEXT_LEFT_X;
    left_rect.y = row * CUE_TEXT_ROWS;
    left_rect.w = 0x40;
    left_rect.h = CUE_TEXT_ROWS;
    ClearImage(&left_rect, 0, 0, 0);

    right_rect.x = CUE_TEXT_RIGHT_X;
    right_rect.y = row * CUE_TEXT_ROWS;
    right_rect.w = 0x40;
    right_rect.h = CUE_TEXT_ROWS;
    ClearImage(&right_rect, 0, 0, 0);

    draw_double_byte_text(frame->left_text, CUE_TEXT_LEFT_X, row * CUE_TEXT_ROWS);
    draw_double_byte_text(frame->right_text, CUE_TEXT_RIGHT_X, row * CUE_TEXT_ROWS);
}
