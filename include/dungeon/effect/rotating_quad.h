#ifndef DUNGEON_EFFECT_ROTATING_QUAD_H
#define DUNGEON_EFFECT_ROTATING_QUAD_H
#include "common.h"
#include "shared/sprite_frame_state.h"

typedef struct RotatingQuadVertex {
    u16 x, y, z, pad;
} RotatingQuadVertex;

typedef struct RotatingQuadColor {
    u8 r, g, b, pad;
} RotatingQuadColor;


/* Lifetime, vertices and fading color pairs shared by the rotating quad callbacks. */
typedef struct RotatingFadeQuadBody {
    u8 pad_00[0x1A];
    s16 frames_left;
    u8 pad_1C[0x18];
    RotatingQuadVertex vertices[4];
    SpriteColor colors[2];
} RotatingFadeQuadBody;

#endif
