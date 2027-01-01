#include "common.h"
#include "sdk/libgpu_types.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene.h"

/* Draws a wrapped tile column with vertical scrolling and top-edge clipping. */
void old_slots_draw_reel(s16 column, s16 row, s16 scroll_y) {
    RECT rect;
    s32 row_offset;
    s32 top_offset;
    s32 draw_x;
    s32 draw_y;
    s16 row_base;
    s32 tile_id;

    row_base = row + SLOTS_STRIP_LENGTH;
    draw_x = (column << 4) + 384;

    rect.w = 16;
    rect.h = 32;

    for (row_offset = -1; row_offset < SLOTS_ROWS; row_offset++) {
        if (row_offset >= SLOT_BOTTOM_ROW || scroll_y != 0) {
            tile_id = slot_machine_symbol_strips[column][(row_base + row_offset) % SLOTS_STRIP_LENGTH];
            rect.x = ((tile_id & 3) << 4) + 384;
            rect.y = (tile_id >> 2) << 5;
            top_offset = ((SLOT_TOP_ROW - row_offset) << 5) - scroll_y;
            draw_y = top_offset + 128;
            if (top_offset < 0) {
                rect.y -= top_offset;
                rect.h = top_offset + 32;
                draw_y = 128;
            }
            old_minigame_MoveImage(&rect, draw_x, draw_y);
        }
    }
}
