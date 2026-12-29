#include "shared/object_node.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"



#include "dungeon/effect/sprite_effect_count_data.h"

/* Eases a sprite into place and brightness, then fades and removes it. With radius_scale 0, the ring's first sprite
 * also starts a linked chain and ring sparks. */
void update_ring_effect(FollowingColorBlendEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 radius_scale;
    s32 brightness_gap;
    s16 stateId;
    u16 scale_y;
    s32 byteValue;
    s32 nextByteValue;
    u8 tickCountNext;
    u8 brightness;

    sprite_effect_update_count++;
    stateId = body->stage;
    switch (stateId) {
    case 0:
        scale_y = sprite->scale_y;
        byteValue = sprite->color.c.r;
        sprite->scale_y = scale_y + ((ONE - scale_y) / body->stage_ticks);
        brightness_gap = COLOR_NEUTRAL_LEVEL - byteValue;
        radius_scale = body->radius_scale;
        nextByteValue = byteValue + ((brightness_gap - radius_scale) / body->stage_ticks);
        sprite->color.c.r = nextByteValue;
        sprite->color.c.g = nextByteValue;
        sprite->color.c.b = nextByteValue;
        position->x.w.i += (body->target_x - position->x.w.i) / body->stage_ticks;
        position->y.w.i += (body->target_y - position->y.w.i) / body->stage_ticks;
        position->z.w.i += (body->target_z - position->z.w.i) / body->stage_ticks;
        body->stage_ticks--;
        if (body->stage_ticks <= 0) {
            body->stage_ticks = 0x10;
            sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL;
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
                body->spawn_z, dungeon_player_actor->creature.facing) == 0) {
                break;
            }
            spawn_screen_copy_ring(body->spawn_x, body->spawn_y,
                body->spawn_z);
        }
        body->stage_ticks = 0x10;
        body->stage++;
        break;
    case 2:
        brightness = sprite->color.c.r;
        brightness -= brightness / body->stage_ticks;
        sprite->color.c.r = brightness;
        sprite->color.c.g = brightness;
        sprite->color.c.b = brightness;
        body->stage_ticks--;
        if (body->stage_ticks <= 0) {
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
    tickCountNext = ring_sprite_command[9] + 1;
    ring_sprite_command[9] = tickCountNext;
    if (tickCountNext >= 0x20) {
        ring_sprite_command[9] = 0;
    }
}
