#include "town/minigame/tako.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/minigame/effect.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/minigame.h"
#include "town/minigame/tako_child_body.h"

/* Runs a Tako target: it comes up from the ground, throws when the game says so, then sinks back and is removed. */
void update_tako_target(TakoChildBody *target, ObjectPosition *position, SpriteFrameState *sprite) {
    TakoMinigameState *controller = target->parent;
    s32 game_flags;
    s32 particles_left;
    s32 random_value;
    s32 particle_x;

    if (target->flags & TAKO_TARGET_DARKEN) {
        if (sprite->color.c.r) {
            sprite->color.word += 0xfffefeff;
        }
    }

    game_flags = controller->flags;
    controller->flags = game_flags | TAKO_GAME_TARGET_ALIVE;
    if (target->flags & TAKO_TARGET_SHOT_ALIVE) {
        controller->flags = game_flags | TAKO_GAME_TARGET_ALIVE | TAKO_GAME_SHOT_ALIVE;
    }

    advance_sprite_animation_and_textures(sprite);
    if (target->flags & TAKO_TARGET_THROWING) {
        if (sprite->frame_entry == tako_minigame_sprites) {
            select_record_entry_and_value(sprite, tako_target_alternate_sprite_frames, 0);
        }
    }
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, tako_minigame_sprites, 0);
    }

    switch (target->state) {

    case TAKO_TARGET_COME_UP:
        if (position->z.v > 0) {
            position->z.v += position->velocity_z.v;
            for (particles_left = 3; particles_left >= 0; particles_left--) {
                random_value = rand();
                particle_x = position->x.v;
                particle_x += ((random_value & 0xff) - 128) << 14;
                random_value = rand();
                create_tinted_animated_particle(COLOR_NEUTRAL, particle_x, position->y.v + 0x80000,
                                                (random_value & 0xf) << 16);
            }
            break;
        }
        position->z.v = 0;
        position->velocity_z.v = 0;
        target->state = TAKO_TARGET_READY;
        break;

    case TAKO_TARGET_READY:
        if (controller->flags & TAKO_GAME_THROW) {
            TakoProjectileBody projectile;
            TakoRoundTiming *round = &tako_target_timing_table[controller->timing_pattern][controller->round];
            TakoThrowTiming *throw_timing = &round->throws[target->throw_index];

            projectile.timer = throw_timing->timer;
            projectile.velocity_x = throw_timing->velocity_x;
            projectile.acceleration_x = throw_timing->acceleration_x;
            projectile.phase = TAKO_SHOT_WIND_UP;
            projectile.flags = 0;
            projectile.target = target;
            create_tako_projectile(&projectile, position->y.v, 0);
        }
        break;

    case TAKO_TARGET_WAIT: {
        s32 timer_left = --target->timer;
        if ((s16)timer_left <= 0) {
            if (target->throw_index == TAKO_THROW_RED_TRAIL) {
                create_timed_sound(90);
            }
            position->velocity_z.v = WORLD_UNITS(4);
            target->state = TAKO_TARGET_SINK;
        }
    } break;

    case TAKO_TARGET_SINK:
        if (position->z.v <= 0x7fffff) {
            s32 height = position->z.v + position->velocity_z.v;
            position->z.v = height;
            if (height <= 0x3fffff) {
                for (particles_left = 3; particles_left >= 0; particles_left--) {
                    random_value = rand();
                    particle_x = random_value & 0xff;
                    particle_x -= 0x80;
                    particle_x <<= 14;
                    particle_x += 0x5600000;
                    random_value = rand();
                    create_tinted_animated_particle(COLOR_NEUTRAL, particle_x, position->y.v + 0x80000,
                                                    (random_value & 0xf) << 16);
                }
            }
            break;
        }
        target->timer = 2;
        target->state = TAKO_TARGET_REMOVE;
        break;

    case TAKO_TARGET_REMOVE: {
        s32 timer_left = --target->timer;
        if ((s16)timer_left <= 0) {
            unlink_scene_list_node(&target->scene);
            NODE_MARK_REMOVE(target);
        }
    }
    }
    target->flags &= ~TAKO_TARGET_DARKEN;
}
