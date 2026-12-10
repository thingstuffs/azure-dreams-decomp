#include "shared/object_node.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"



   /* D_800E3D7C[0] in update_ring_effect */

#include "dungeon/effect/sprite_effect_count_data.h"

/* Eases a sprite into position and brightness, optionally spawns a ring, then fades and removes the
   sprite. */
void update_ring_effect(FollowingColorBlendEffectBody *state, ObjectPosition *values, SpriteFrameState *parameters) {
    s16 value0A;
    s16 value3C;
    s32 byteDistance;
    s16 timerNextFirst;
    s16 timerNextSecond;
    s16 stateId;
    u16 value1E;
    s32 byteValue;
    s32 nextByteValue;
    u8 tickCountNext;
    u8 byteNext;

    sprite_effect_update_count++;
    stateId = state->stage;
    switch (stateId) {
    case 0:
        value1E = parameters->scale_y;
        byteValue = parameters->color.c.r;
        parameters->scale_y = (u16)(value1E + ((s32)(0x1000 - value1E) / state->stage_ticks));
        byteDistance = 0x80 - byteValue;
        value3C = state->radius_scale;
        nextByteValue = byteValue + ((byteDistance - value3C) / state->stage_ticks);
        parameters->color.c.r = nextByteValue;
        parameters->color.c.g = nextByteValue;
        parameters->color.c.b = nextByteValue;
        values->x.w.i = (s16)((u16)values->x.w.i + ((s32)(state->target_x
            - values->x.w.i) / state->stage_ticks));
        values->y.w.i = (s16)((u16)values->y.w.i + ((s32)(state->target_y
            - values->y.w.i) / state->stage_ticks));
        value0A = values->z.w.i;
        values->z.w.i = (values->z.w.i + ((s32)(state->target_z
            - value0A) / state->stage_ticks));
        timerNextFirst = (u16)state->stage_ticks - 1;
        state->stage_ticks = timerNextFirst;
        if ((timerNextFirst << 0x10) <= 0) {
            state->stage_ticks = 0x10;
            parameters->scale_y = 0x1000;
            parameters->color.word = 0x00808080;
            if (state->radius_scale != 0) {
                state->stage = 2;
            } else {
                state->stage++;
            }
        }
        break;
    case 1:
        if (state->ring_index == 0) {
            if (create_linked_object_chain(state->spawn_x, state->spawn_y,
                state->spawn_z, dungeon_actor_ring_anchor->facing) == 0) {
                break;
            }
            spawn_ring_sparks(state->spawn_x, state->spawn_y,
                state->spawn_z);
        }
        state->stage_ticks = 0x10;
        state->stage++;
        break;
    case 2:
        byteNext = parameters->color.c.r;
        byteNext -= (s32)byteNext / state->stage_ticks;
        parameters->color.c.r = byteNext;
        parameters->color.c.g = byteNext;
        parameters->color.c.b = byteNext;
        timerNextSecond = (u16)state->stage_ticks - 1;
        state->stage_ticks = timerNextSecond;
        if ((timerNextSecond << 0x10) <= 0) {
            NODE_HEADER(state)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    if (state->ring_index != 0) {
        return;
    }
    if (state->radius_scale != 0) {
        return;
    }
    tickCountNext = ring_effect_work[9] + 1;
    ring_effect_work[9] = tickCountNext;
    if ((u32)(tickCountNext & 0xFF) >= 0x20U) {
        ring_effect_work[9] = 0;
    }
}
