#ifndef DUNGEON_OVL_191284C_H
#define DUNGEON_OVL_191284C_H
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "m2c_compat.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"
/* gv in func_8002404C */


typedef struct Row_818F2800_S_BODY_2 {
    u8 unk_00;
    u8 unk_01;
    u8 pad_02[0x1];
    s8 unk_03;
    u16 unk_04;
    u16 unk_06;
    void *unk_08;
} Row_818F2800_S_BODY_2;   /* sp in func_8002404C */

/* Local rotation and the previous strip's right edge for each of the two halves. */
typedef struct SpriteStripProjection {
    MATRIX rotation;
    s16 top_x[2];
    u8 pad_24[4];
    s16 bottom_x[2];
    u8 pad_2C[4];
    s16 top_y[2];
    u8 pad_34[4];
    s16 bottom_y[2];
    u8 pad_3C[4];
} SpriteStripProjection;

/* Builds textured quad strips and adds visible quads to the ordering table. */

/* Render each linked effect, using its appearance field as the draw parameter. */

/* Projects linked points and queues shaded tiles with draw-mode packets. */

#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgpu.h"

void render_textured_effect_parts(BoltBurst *geometry, ObjectPosition *position, SpriteFrameState *state, s32 depth_offset);
s32 draw_linked_gap_effects(BoltBurst *state, ObjectPosition *position, SpriteFrameState *appearance);
s32 choose_random_sign(void);
#endif
