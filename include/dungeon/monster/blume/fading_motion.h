#ifndef DUNGEON_MONSTER_BLUME_FADING_MOTION_H
#define DUNGEON_MONSTER_BLUME_FADING_MOTION_H

#include "common.h"
#include "shared/sprite_part_command.h"

/* Body of the effect that cast_blume_targeted_spell creates and update_fading_motion_effect advances. */
typedef struct BlumeFadingMotionBody {
    u16 unk_00;
    u8 initial_red;
    u8 initial_green;
    u8 initial_blue;
    u8 pad_05[0x1F];
    s16 ticks_left;
    u8 pad_26[0x4];
    u16 height_step;
    u16 rise_step;
    u8 pad_2E[0x6];
    SpritePartTexture sprite_part;
    u8 pad_40[0xE];
    s16 width;
    u16 height;
} BlumeFadingMotionBody;

#endif
