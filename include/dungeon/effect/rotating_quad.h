#ifndef DUNGEON_EFFECT_ROTATING_QUAD_H
#define DUNGEON_EFFECT_ROTATING_QUAD_H
#include "common.h"
#include "shared/dungeon_trail_views.h"
#include "shared/sprite_frame_state.h"

/* Lifetime, vertices and fading color pairs shared by the rotating quad callbacks. */
typedef struct RotatingFadeQuadBody {
    u8 pad_00[0x1A];
    s16 frames_left;
    u8 pad_1C[0x18];
    DungeonVertex vertices[4];
    SpriteColor colors[2];
} RotatingFadeQuadBody;

#endif
