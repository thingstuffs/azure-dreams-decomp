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
void update_ring_effect(FollowingColorBlendEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 value3C;
    s32 byteDistance;
    s16 stateId;
    u16 value1E;
    s32 byteValue;
    s32 nextByteValue;
    u8 tickCountNext;
    u8 byteNext;

    sprite_effect_update_count++;
    stateId = body->stage;
    switch (stateId) {
    case 0:
        value1E = sprite->scale_y;
        byteValue = sprite->color.c.r;
        sprite->scale_y = value1E + ((s32)(0x1000 - value1E) / body->stage_ticks);
        byteDistance = 0x80 - byteValue;
        value3C = body->radius_scale;
        nextByteValue = byteValue + ((byteDistance - value3C) / body->stage_ticks);
        sprite->color.c.r = nextByteValue;
        sprite->color.c.g = nextByteValue;
        sprite->color.c.b = nextByteValue;
        position->x.w.i = ((u16)position->x.w.i + ((s32)(body->target_x
            - position->x.w.i) / body->stage_ticks));
        position->y.w.i = ((u16)position->y.w.i + ((s32)(body->target_y
            - position->y.w.i) / body->stage_ticks));
        position->z.w.i = (position->z.w.i + ((s32)(body->target_z
            - position->z.w.i) / body->stage_ticks));
        body->stage_ticks--;
        if ((s16)body->stage_ticks <= 0) {
            body->stage_ticks = 0x10;
            sprite->scale_y = 0x1000;
            sprite->color.word = 0x00808080;
            if (body->radius_scale != 0) {
                body->stage = 2;
            } else {
                body->stage++;
            }
        }
        break;
    case 1:
        if (body->ring_index == 0) {
            if (create_linked_object_chain(body->spawn_x, body->spawn_y,
                body->spawn_z, dungeon_actor_ring_anchor->facing) == 0) {
                break;
            }
            spawn_ring_sparks(body->spawn_x, body->spawn_y,
                body->spawn_z);
        }
        body->stage_ticks = 0x10;
        body->stage++;
        break;
    case 2:
        byteNext = sprite->color.c.r;
        byteNext -= (s32)byteNext / body->stage_ticks;
        sprite->color.c.r = byteNext;
        sprite->color.c.g = byteNext;
        sprite->color.c.b = byteNext;
        body->stage_ticks--;
        if ((s16)body->stage_ticks <= 0) {
            NODE_MARK_REMOVE(body);
        }
        break;
    }

    if (body->ring_index != 0) {
        return;
    }
    if (body->radius_scale != 0) {
        return;
    }
    tickCountNext = ring_effect_work[9] + 1;
    ring_effect_work[9] = tickCountNext;
    if ((u32)(tickCountNext & 0xFF) >= 0x20U) {
        ring_effect_work[9] = 0;
    }
}
