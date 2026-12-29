#ifndef DUNGEON_MONSTER_BLUME_FADING_MOTION_H
#define DUNGEON_MONSTER_BLUME_FADING_MOTION_H

#include "common.h"
#include "shared/sprite_part_command.h"

/* Projection of the fading spell sprite. */
enum {
    BLUME_NEAR_DEPTH = 10,
    BLUME_CENTER_X = 160,
    BLUME_CENTER_Y = 120,
    BLUME_UV_CARRY = 0x100
};
#define BLUME_DEPTH_COUNT 470U

/* Created when Blume releases its spell and used by its fading-motion callback. */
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
