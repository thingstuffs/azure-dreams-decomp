#ifndef DUNGEON_EFFECT_ROTATING_QUAD_H
#define DUNGEON_EFFECT_ROTATING_QUAD_H
#include "common.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "shared/sprite_frame_state.h"

/* Each point occupies eight bytes. The drawers copy Z separately. */
typedef struct RotatingQuadVertex {
    ScratchPair xy;
    s16 z;
    u16 pad;
} RotatingQuadVertex;

/* Lifetime, vertices and fading color pairs shared by the rotating quad callbacks. */
typedef struct RotatingFadeQuadBody {
    u8 pad_00[0x1A];
    s16 frames_left;
    u8 pad_1C[0x18];
    RotatingQuadVertex vertices[4];
    SpriteColor edge_01, edge_23;
} RotatingFadeQuadBody;

#endif
