#include "common.h"
#include "sdk/libgpu.h"
#include "town/minigame.h"
#include "town/minigame/column_tiles_data.h"

enum { SLOT_TILE_COLUMN_MASK = 3 };

/* Draws a scrolling column of tiles, clipping at the top edge. */
void draw_scrolling_column(s16 column, s16 tile_index, s16 scroll_y)
{
    RECT rect;
    s32 dest_x;
    s16 base_index;
    s16 src_y;
    s32 row_y;
    s32 dest_y;
    s32 row;
    s32 tile;

    base_index = tile_index + 0xC;
    dest_x = (column * 0x10) + 0x180;
    rect.w = 0x10;
    rect.h = 0x20;
    for (row = -1; row < SLOTS_ROWS; row++) {
        if ((row >= 0) || (scroll_y != 0)) {
            tile = slot_machine_column_tiles[column][(base_index + row) % 12];
            row_y = ((2 - row) << 5) - scroll_y;
            dest_y = row_y + 0x80;
            rect.x = ((tile & SLOT_TILE_COLUMN_MASK) * 0x10) + 0x180;
            src_y = (tile >> 2) << 5;
            rect.y = src_y;
            if (row_y < 0) {
                dest_y = 0x80;
                rect.y = src_y - row_y;
                rect.h = row_y + 0x20;
            }
            MoveImage(&rect, dest_x, dest_y);
        }
    }
}
