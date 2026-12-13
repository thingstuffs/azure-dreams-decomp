#ifndef DUNGEON_OVL_7E71D800_H
#define DUNGEON_OVL_7E71D800_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/object_flags.h"
#include "records/Rec_func_800249DC_arg0.h"
#include "shared/game_work.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/particle.h"
typedef struct Row_818E71DC_S_800249DC_1 {
    u8 pad_00[0x10];
    s32 unk_10;
} Row_818E71DC_S_800249DC_1;   /* temp_ptr in func_800249DC */


/* Advance the target, ease the position toward it, and update visual brightness and flags. */

/* Advances the effect state and frame coordinates, setting flags when its timer expires. */
#ifndef NULL
#define NULL 0
#endif

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} Row_818E747C_Point3;

typedef struct {
    s16 x;
    s16 y;
} Row_818E747C_Point2;

/* Draw four jittered textured strips for each node in the linked list. */


typedef struct Row_818E786C_S_8002506C_2 {
    u16 unk_00;
    u16 unk_02;
} Row_818E786C_S_8002506C_2;   /* temp_v1 in func_8002506C */

/* Copy the selected pair of table values into the linked record. */
void func_80065770();
extern u8 target_sprite_scale_pairs[24];
void move_effect_toward_target(Rec_func_800249DC_arg0 *motion, ObjectPosition *position, SpriteFrameState *visual);
void advance_effect_state_and_frame(DirectionalActorEffectBody *effect);
s32 render_linked_jittered_effect_strips(DirectionalActorEffectBody *node_data);
#endif
