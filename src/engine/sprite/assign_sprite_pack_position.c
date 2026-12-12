#include "engine/texture/gp_split_storage.h"

#include "engine/sprite.h"

static u16 shared_scroll_frame_id;
u16 sprite_pack_row_cursor = 0;
u16 sprite_pack_column_cursor = 0;
u16 sprite_pack_max_row_step = 0;
/* Assigns sprite packing coordinates and advances shared cursors, wrapping at 32 and 256. */
void assign_sprite_pack_position(SpritePackTile *state, struct SpriteBundle *unused_image)
{
    s32 row_step;
    s32 col_step;

    if (g_game_work.frame_counter != shared_scroll_frame_id) {
        sprite_pack_max_row_step = 0;
        sprite_pack_column_cursor = 0;
        sprite_pack_row_cursor = 0;
        shared_scroll_frame_id = g_game_work.frame_counter;
    }

    row_step = (s32)(state->width_minus_one + 1) >> 1;
    col_step = state->height_minus_one + 1;

    if ((s32)(sprite_pack_column_cursor + col_step) >= 0x100) {
        sprite_pack_row_cursor = sprite_pack_row_cursor + sprite_pack_max_row_step;
        sprite_pack_column_cursor = 0;
    }

    if ((s32)(sprite_pack_row_cursor + row_step) >= 0x20) {
        sprite_pack_row_cursor = 0;
        sprite_pack_column_cursor = 0;
        sprite_pack_max_row_step = 0;
    }

    state->image_x = sprite_pack_row_cursor << 1;
    state->image_y = sprite_pack_column_cursor;

    if ((s32)sprite_pack_max_row_step < row_step) {
        sprite_pack_max_row_step = (u16)row_step;
    }

    sprite_pack_column_cursor = sprite_pack_column_cursor + col_step;
}
