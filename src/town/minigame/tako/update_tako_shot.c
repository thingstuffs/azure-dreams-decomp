#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "town/minigame/effect.h"
#include "town/minigame/object.h"
#include "town/minigame.h"
#include "town/minigame/tako_child_body.h"

/* The last burst tick schedules removal. The shot stays live until the next update. */
static __inline__ void advance_tako_shot_burst(TakoProjectileBody *projectile) {
    projectile->timer--;
    if (projectile->timer <= 0) {
        projectile->phase = TAKO_SHOT_REMOVE;
    }
}

/* Launch and move a Tako shot, using player distance and button timing to score hits and deflections. Handle the
 * burst effects and remove the shot. */
void update_tako_shot(TakoProjectileBody *projectile, ObjectPosition *position, SpriteFrameState *sprite) {
    TakoChildBody *target;
    TakoMinigameState *owner;
    s32 remaining;
    s32 next_x;
    s32 particle_x;
    s32 rebound_x;
    s32 burst_x;
    s32 y_distance;
    s32 x_jitter;
    s32 burst_z;
    u16 press_age;
    ObjectNodeHeader *effect;
    TakoHitSparkBody *effect_state;
    ObjectPosition *effect_position;
    SpriteFrameState *effect_sprite;
    SpriteFrameState *reference_sprite;

    target = projectile->target;
    target->flags |= TAKO_TARGET_SHOT_ALIVE;
    owner = target->parent;

    if (target->deflect_count == TAKO_BONUS_READY && projectile->phase == TAKO_SHOT_FLIGHT &&
        position->x.v <= 0x4DFFFFF) {
        switch (target->throw_index) {
        case TAKO_THROW_RED_TRAIL:
            sprite->color.c.r = COLOR_CHANNEL_MAX;
            for (remaining = 3; remaining >= 0; remaining--) {
                create_randomized_trail_particle(position);
            }
            break;
        case TAKO_THROW_BRIEF_PARTICLES:
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            for (remaining = 2; remaining >= 0; remaining--) {
                create_brief_randomized_particle(position);
            }
            break;
        case TAKO_THROW_GROW:
            sprite->scale_y += ONE / 8;
            sprite->scale_x = sprite->scale_y;
            break;
        }
    }

    switch (projectile->phase) {
    case TAKO_SHOT_WIND_UP:
        if (projectile->timer == 16) {
            target->flags |= TAKO_TARGET_THROWING;
        } else {
            target->flags &= 0xFFFF & ~TAKO_TARGET_THROWING;
        }
        projectile->timer--;
        if (projectile->timer > 0) {
            break;
        }
        SD_Call(AUDIO_LAUNCH);
        target->parent->shots_launched++;
        projectile->phase = TAKO_SHOT_FLIGHT;
        sprite->flags &= ~SPRITE_HIDDEN;
        break;

    case TAKO_SHOT_FLIGHT:
        projectile->velocity_x += projectile->acceleration_x;
        next_x = position->x.v + projectile->velocity_x;
        position->x.v = next_x;
        if (next_x <= 0x427FFFF) {
            projectile->timer = 6;
            reference_sprite = &reference_tile_object;
            if (reference_sprite->color.c.r >= 9) {
                reference_sprite->color.word -= 0x80808;
            }
            sprite->flags |= SPRITE_HIDDEN;
            SD_Call(AUDIO_REFUSED);
            projectile->phase = TAKO_SHOT_BURST;
            break;
        }
        y_distance = view_reference_entity.y.v - position->y.v;
        y_distance = abs(y_distance);
        if (y_distance > 0x200000 || next_x > 0x43FFFFF || (projectile->flags & TAKO_SHOT_ANSWERED)) {
            break;
        }
        press_age = owner->press_ticks - TAKO_RESPONSE_START;
        if (press_age < TAKO_DEFLECT_WINDOW) {
            SD_Call(AUDIO_BURST_OR_DEFLECT);
            projectile->velocity_x = 0x180000;
            projectile->phase = TAKO_SHOT_DEFLECTED;
            projectile->flags |= TAKO_SHOT_ANSWERED;
            target->deflect_count++;
            target->parent->score += TAKO_DEFLECT_POINTS;
            if (target->deflect_count == TAKO_BONUS_DEFLECTIONS) {
                target->parent->score += TAKO_BONUS_POINTS;
            }
            break;
        }
        if (press_age >= TAKO_RESPONSE_WINDOW) {
            break;
        }

        SD_Call(AUDIO_ATTACK_OR_REACTION);
        remaining = 1;
        projectile->flags |= TAKO_SHOT_ANSWERED;
        target->parent->score++;
        do {
            effect = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (effect != NULL) {
                effect_state = NODE_BODY(effect);
                effect->update_callback = drift_and_shrink_reaction_effect;
                register_node(effect, project_sprite_chain);
                effect_position = effect->position;
                effect_sprite = effect->sprite;
                effect_position->x.v = position->x.v;
                effect_position->y.v = position->y.v;
                effect_position->z.v = position->z.v;
                effect_state->drift_x = projectile->velocity_x;
                effect_state->target = target;
                effect_sprite->scale_x = effect_sprite->scale_y = ONE;
                if (remaining != 0) {
                    effect_sprite->source = proximity_reaction_positive_y_sprite_source;
                    effect_position->velocity_y.v = WORLD_UNITS(8);
                } else {
                    effect_sprite->source = proximity_reaction_negative_y_sprite_source;
                    effect_position->velocity_y.v = WORLD_UNITS(-8);
                }
                effect_sprite->frame_index = 0;
                effect_sprite->frame_ticks = 0;
                effect_sprite->color.word = COLOR_NEUTRAL;
            }
            remaining--;
        } while (remaining >= 0);
        projectile->phase = TAKO_SHOT_REMOVE;
        break;

    case TAKO_SHOT_BURST:
        for (remaining = 7; remaining >= 0; remaining--) {
            x_jitter = (rand() & 0xFF) - 0x80;
            particle_x = position->x.v + (x_jitter << 14);
            create_tinted_animated_particle(TAKO_BURST_PARTICLE_COLOR, particle_x, position->y.v + 0x80000,
                                            ((rand() % 80) << 16) - (80 << 16));
        }
        advance_tako_shot_burst(projectile);
        break;

    case TAKO_SHOT_DEFLECTED:
        target->flags |= TAKO_TARGET_DARKEN;
        rebound_x = position->x.v + projectile->velocity_x;
        position->x.v = rebound_x;
        if (rebound_x > 0x55FFFFF) {
            projectile->timer = 5;
            SD_Call(AUDIO_PUT_DOWN);
            projectile->phase = TAKO_SHOT_DEFLECTED_BURST;
        }
        break;

    case TAKO_SHOT_DEFLECTED_BURST:
        target->flags |= TAKO_TARGET_DARKEN;
        for (remaining = 7; remaining >= 0; remaining--) {
            burst_x = (((rand() & 0xFF) - 0x80) << 14) + 0x5600000;
            burst_z = ((rand() & 0x3F) << 16) - (64 << 16);
            create_tinted_animated_particle(TAKO_BURST_PARTICLE_COLOR, burst_x, position->y.v + 0x80000, burst_z);
        }
        advance_tako_shot_burst(projectile);
        break;

    case TAKO_SHOT_REMOVE:
        target->flags &= 0xFFFF & ~TAKO_TARGET_SHOT_ALIVE;
        NODE_MARK_REMOVE(projectile);
        break;
    }
}
