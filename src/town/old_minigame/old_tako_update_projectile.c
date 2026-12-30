#include "common.h"
#include "shared/audio_commands.h"
#include "town/scene/collection.h"
#include "shared/entity.h"
#include "shared/minigame_body.h"
#include "shared/vector.h"
#include "town/scene/effect.h"
#include "sdk/libc.h"
#include "town/scene/animation.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "town/scene/motion.h"
#include "town/minigame/effect.h"


static __inline__ void mark_tako_shot_for_removal(u16 *node_flags)
{
    *node_flags |= NODE_REMOVE;
    scene_object_flags |= OBJECT_REMOVE_PENDING;
}

/* A projectile of the older tako game: runs its modes, counts a hit and updates its sprite. */
void old_tako_update_projectile(TakoProjectileBody *shot, ObjectPosition *shot_position, SpriteFrameState *sprite) {
    ObjectNodeHeader *child;
    TakoHitSparkBody *split_body;
    s16 new_scale;
    s32 rebound_x;
    s32 count;
    s32 x;
    s32 rnd;
    s32 burst_x;
    s32 burst_z;
    s16 scale;
    u16 press_age;
    TakoChildBody *thrower;
    TakoMinigameState *controller;
    ObjectPosition *child_motion;
    TakoMinigameState *score_body;
    TakoMinigameState *split_score_body;
    SpriteFrameState *child_sprite;
    SpriteColor *reference_color;
    s32 delta;

    thrower = shot->target;
    thrower->flags |= TAKO_TARGET_SHOT_ALIVE;
    controller = thrower->parent;

    if (thrower->deflect_count == TAKO_BONUS_READY) {
        if (shot->phase == TAKO_SHOT_FLIGHT && shot_position->x.v < WORLD_UNITS(0x4E0)) {
            switch (thrower->throw_index) {
            case TAKO_THROW_RED_TRAIL:
                sprite->color.c.r = COLOR_CHANNEL_MAX;
                for (count = 3; count >= 0; count--) {
                    old_tako_create_trail_particle(shot_position);
                }
                break;
            case TAKO_THROW_BRIEF_PARTICLES:
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                for (count = 2; count >= 0; count--) {
                    old_tako_create_brief_particle(shot_position);
                }
                break;
            case TAKO_THROW_GROW:
                new_scale = sprite->scale_y + 0x200;
                sprite->scale_x = sprite->scale_y = new_scale;
                break;
            }
        }
    }

    switch (shot->phase) {
    case TAKO_SHOT_WIND_UP:
        if (shot->timer == 0x10) {
            thrower->flags |= TAKO_TARGET_THROWING;
        } else {
            thrower->flags &= ~TAKO_TARGET_THROWING;
        }
        shot->timer--;
        if (shot->timer > 0) {
            break;
        }
        old_minigame_SD_Call(AUDIO_LAUNCH);
        thrower->parent->shots_launched++;
        shot->phase = TAKO_SHOT_FLIGHT;
        sprite->flags &= ~SPRITE_HIDDEN;
        break;

    case TAKO_SHOT_FLIGHT:
        shot->velocity_x += shot->acceleration_x;
        shot_position->x.v += shot->velocity_x;
        if (shot_position->x.v < WORLD_UNITS(0x428)) {
            shot->timer = 6;
            reference_color = &devkit_reference_tile_object.color;
            if (reference_color->c.r >= 9U) {
                reference_color->word += 0xFFF7F7F8;
            }
            sprite->flags |= SPRITE_HIDDEN;
            old_minigame_SD_Call(AUDIO_REFUSED);
            shot->phase = TAKO_SHOT_BURST;
            break;
        }

        delta = town_motion_state.y.v - shot_position->y.v;
        delta = abs(delta);
        if (delta > 0x200000) {
            break;
        }
        if (shot_position->x.v >= WORLD_UNITS(0x440)) {
            break;
        }
        if (shot->flags & TAKO_SHOT_ANSWERED) {
            break;
        }

        press_age = controller->press_ticks - TAKO_RESPONSE_START;
        if (press_age < TAKO_DEFLECT_WINDOW) {
            old_minigame_SD_Call(AUDIO_BURST_OR_DEFLECT);
            shot->velocity_x = 0x180000;
            shot->phase = TAKO_SHOT_DEFLECTED;
            shot->flags |= TAKO_SHOT_ANSWERED;
            score_body = thrower->parent;
            thrower->deflect_count++;
            score_body->score += TAKO_DEFLECT_POINTS;
            if (thrower->deflect_count == TAKO_BONUS_DEFLECTIONS) {
                score_body = thrower->parent;
                score_body->score += TAKO_BONUS_POINTS;
            }
            break;
        }
        if (press_age >= TAKO_RESPONSE_WINDOW) {
            break;
        }

        old_minigame_SD_Call(AUDIO_ATTACK_OR_REACTION);
        shot->flags |= TAKO_SHOT_ANSWERED;
        split_score_body = thrower->parent;
        count = 1;
        split_score_body->score++;
        scale = ONE;
        for (; count >= 0; count--) {
            child = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (child != NULL) {
                child->update_callback = old_tako_drift_and_shrink_effect;
                old_minigame_register_node(child, old_minigame_project_sprite_chain);
                child_motion = child->position;
                child_sprite = child->sprite;
                child_motion->x.v = shot_position->x.v;
                child_motion->y.v = shot_position->y.v;
                child_motion->z.v = shot_position->z.v;
                split_body = NODE_BODY(child);
                split_body->drift_x = shot->velocity_x;
                split_body->target = thrower;
                child_sprite->scale_x = child_sprite->scale_y = scale;
                if (count != 0) {
                    child_sprite->source = old_tako_split_positive_y_sprite_source;
                    child_motion->velocity_y.v = WORLD_UNITS(8);
                } else {
                    child_sprite->source = old_tako_split_negative_y_sprite_source;
                    child_motion->velocity_y.v = WORLD_UNITS(-8);
                }
                child_sprite->frame_index = 0;
                child_sprite->frame_ticks = 0;
                child_sprite->color.word = COLOR_NEUTRAL;
            }
        }
        shot->phase = TAKO_SHOT_REMOVE;
        break;

    case TAKO_SHOT_BURST:
        for (count = 7; count >= 0; count--) {
            x = (((old_minigame_rand() & 0xFF) - 0x80) << 14) + shot_position->x.v;
            rnd = old_minigame_rand();
            old_tako_create_tinted_particle(TAKO_BURST_PARTICLE_COLOR, x, shot_position->y.v + 0x80000,
                          ((rnd % 80) << 16) + 0xFFB00000);
        }
        shot->timer--;
        if (shot->timer <= 0) {
            shot->phase = TAKO_SHOT_REMOVE;
        }
        break;

    case TAKO_SHOT_DEFLECTED:
        thrower->flags |= TAKO_TARGET_DARKEN;
        rebound_x = shot_position->x.v + shot->velocity_x;
        shot_position->x.v = rebound_x;
        if (rebound_x >= WORLD_UNITS(0x560)) {
            shot->timer = 5;
            old_minigame_SD_Call(AUDIO_PUT_DOWN);
            shot->phase = TAKO_SHOT_DEFLECTED_BURST;
        }
        break;

    case TAKO_SHOT_DEFLECTED_BURST:
        thrower->flags |= TAKO_TARGET_DARKEN;
        for (count = 7; count >= 0; count--) {
            burst_x = (((old_minigame_rand() & 0xFF) - 0x80) << 14) + WORLD_UNITS(0x560);
            burst_z = ((old_minigame_rand() & 0x3F) << 16) | 0xFFC00000;
            old_tako_create_tinted_particle(TAKO_BURST_PARTICLE_COLOR, burst_x, shot_position->y.v + 0x80000, burst_z);
        }

        shot->timer--;
        if (shot->timer <= 0) {
            shot->phase = TAKO_SHOT_REMOVE;
        }
        break;

    case TAKO_SHOT_REMOVE:
        thrower->flags &= ~TAKO_TARGET_SHOT_ALIVE;
        mark_tako_shot_for_removal(&NODE_HEADER(shot)->flags);
        break;

    default:
        break;
    }
}
