#include "common.h"
#include "dungeon/menu.h"
#include "shared/sprite_part_command.h"

/* Stores a scaled input as the bar part's width and its complement relative to 0x57 as its horizontal offset. */
void set_hud_bar_fill(SpritePartCommand *command, s32 input_value) {
    s32 scaled_value = (s16)input_value;

    if (scaled_value < 0x80) {
        s32 half_value = scaled_value / 2;

        scaled_value = half_value + 1;
    } else {
        scaled_value = 0x40;
    }
    command->offset_x = 0x57 - scaled_value;
    command->data.texture.width = scaled_value;
}
