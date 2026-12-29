#include "common.h"
#include "dungeon/menu.h"
#include "shared/sprite_part_command.h"

/* Stores a scaled input as the bar part's width and its complement relative to 0x57 as its horizontal offset. */
void set_hud_bar_fill(SpritePartCommand *command, s32 hp) {
    s32 fill_width = (s16)hp;

    if (fill_width < 0x80) {
        s32 half_value = fill_width / 2;

        fill_width = half_value + 1;
    } else {
        fill_width = 0x40;
    }
    command->offset_x = 0x57 - fill_width;
    command->data.texture.width = fill_width;
}
