#ifndef DUNGEON_OVL_191284C_H
#define DUNGEON_OVL_191284C_H
#include "common.h"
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



typedef struct Row_818F2800_S_BODY_5 {
    u8 pad_00[0x20];
    s16 unk_20;
    u8 pad_22[0x6];
    s16 unk_28;
    u8 pad_2A[0x6];
    s16 unk_30;
    u8 pad_32[0x6];
    s16 unk_38;
} Row_818F2800_S_BODY_5;   /* rp in func_8002404C */

typedef struct Row_818F2800_S_BODY_6 {
    u8 pad_00[0x20];
    u16 unk_20;
    u8 pad_22[0x6];
    u16 unk_28;
    u8 pad_2A[0x6];
    u16 unk_30;
    u8 pad_32[0x6];
    u16 unk_38;
} Row_818F2800_S_BODY_6;   /* q in func_8002404C */

   /* gp[0] in func_8002404C */

/* Builds textured quad strips and adds visible quads to the ordering table. */

/* Render each linked effect, using its appearance field as the draw parameter. */
   /* ctx in func_800248EC */

typedef struct Row_818F30EC_S_800248EC_2 {
    u8 pad_00[0x3];
    u8 unk_03;
    u32 unk_04;
} Row_818F30EC_S_800248EC_2;   /* packet in func_800248EC */

   /* final_ctx in func_800248EC */

/* Projects linked points and queues shaded tiles with draw-mode packets. */

#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgpu.h"

void render_textured_effect_parts(BoltBurst *geometry, ObjectPosition *position, SpriteFrameState *state, s32 depth_offset);
s32 draw_linked_gap_effects(BoltBurst *state, ObjectPosition *position, SpriteFrameState *appearance);
s32 choose_random_sign(void);
#endif
