#include "shared/object_node.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"

#include "dungeon/effect/sprite_effect_count_data.h"

/* Values of FollowingColorBlendEffectBody.stage. */
enum RingStage {
    RING_EASE_IN = 0, /* The ring sprite eases to full height and brightness at its target position */
    RING_SPAWN = 1, /* Let the first member retry creating the chain and spawn the screen copy ring before fading */
    RING_FADE = 2, /* The sprite dims to black over 16 ticks and disappears */
};

/* Eases a sprite into place and brightness, then fades and removes it. With radius_scale 0, the ring's first sprite
 * also starts a linked chain and ring sparks. */
void update_ring_effect(FollowingColorBlendEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 radius_scale;
    s32 brightness_gap;
    s16 stateId;
    u16 scale_y;
    s32 fade_in_brightness;
    s32 next_brightness;
    u8 next_tex_v;
    u8 brightness;

    sprite_effect_update_count++;
    stateId = body->stage;
    switch (stateId) {
    case RING_EASE_IN:
        scale_y = sprite->scale_y;
        fade_in_brightness = sprite->color.c.r;
        sprite->scale_y = scale_y + ((ONE - scale_y) / body->stage_ticks);
        brightness_gap = COLOR_NEUTRAL_LEVEL - fade_in_brightness;
        radius_scale = body->radius_scale;
        next_brightness = fade_in_brightness + ((brightness_gap - radius_scale) / body->stage_ticks);
        sprite->color.c.r = next_brightness;
        sprite->color.c.g = next_brightness;
        sprite->color.c.b = next_brightness;
        position->x.w.i += (body->target_x - position->x.w.i) / body->stage_ticks;
        position->y.w.i += (body->target_y - position->y.w.i) / body->stage_ticks;
        position->z.w.i += (body->target_z - position->z.w.i) / body->stage_ticks;
        body->stage_ticks--;
        if (body->stage_ticks <= 0) {
            body->stage_ticks = 16;
            sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL;
            if (body->radius_scale != 0) {
                body->stage = RING_FADE;
            } else {
                body->stage++;
            }
        }
        break;
    case RING_SPAWN:
        if (body->ring_index == 0) {
            if (create_linked_object_chain(body->spawn_x, body->spawn_y,
                                           body->spawn_z, dungeon_player_actor->actor.creature.facing) == NULL) {
                break;
            }
            spawn_screen_copy_ring(body->spawn_x, body->spawn_y,
                                   body->spawn_z);
        }
        body->stage_ticks = 16;
        body->stage++;
        break;
    case RING_FADE:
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
    next_tex_v = ring_sprite_command[9] + 1;
    ring_sprite_command[9] = next_tex_v;
    if (next_tex_v >= 32) {
        ring_sprite_command[9] = 0;
    }
}
