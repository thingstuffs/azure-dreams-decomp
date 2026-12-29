#include "engine/texture/gp_split_storage.h"

#include "engine/sprite.h"

static u16 sprite_pack_frame_id;
u16 sprite_pack_x_cursor = 0;
u16 sprite_pack_y_cursor = 0;
u16 sprite_pack_max_x_step = 0;
/* Assigns sprite packing coordinates and advances shared cursors, wrapping at 32 and 256. */
void assign_sprite_pack_position(SpritePackTile *tile, struct SpriteBundle *unused_image)
{
    s32 width_words;
    s32 height;

    if (g_game_work.frame_counter != sprite_pack_frame_id) {
        sprite_pack_max_x_step = 0;
        sprite_pack_y_cursor = 0;
        sprite_pack_x_cursor = 0;
        sprite_pack_frame_id = g_game_work.frame_counter;
    }

    width_words = (tile->width_minus_one + 1) >> 1;
    height = tile->height_minus_one + 1;

    if (sprite_pack_y_cursor + height >= 0x100) {
        sprite_pack_x_cursor += sprite_pack_max_x_step;
        sprite_pack_y_cursor = 0;
    }

    if (sprite_pack_x_cursor + width_words >= 0x20) {
        sprite_pack_x_cursor = 0;
        sprite_pack_y_cursor = 0;
        sprite_pack_max_x_step = 0;
    }

    tile->image_x = sprite_pack_x_cursor << 1;
    tile->image_y = sprite_pack_y_cursor;

    if (sprite_pack_max_x_step < width_words) {
        sprite_pack_max_x_step = width_words;
    }

    sprite_pack_y_cursor += height;
}
