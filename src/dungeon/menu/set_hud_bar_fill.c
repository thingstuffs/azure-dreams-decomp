#include "common.h"
#include "dungeon/menu.h"
#include "shared/sprite_part_command.h"

/* Stores a scaled input as the bar part's width and its complement relative to 87 as its horizontal offset. */
void set_hud_bar_fill(SpritePartCommand *command, s32 hp) {
    s32 fill_width = (s16)hp;

    if (fill_width < 128) {
        s32 half_value = fill_width / 2;

        fill_width = half_value + 1;
    } else {
        fill_width = 64;
    }
    command->offset_x = 87 - fill_width;
    command->data.texture.width = fill_width;
}
