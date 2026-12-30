#include "common.h"
#include "shared/object_node.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "town/scene/animation.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/score_sprite_data.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "town/scene/motion.h"

/* A target of the older tako game: it comes up, throws its projectile on cue, then sinks and is removed. */
void old_tako_update_target(TakoChildBody *target, ObjectPosition *position, SpriteFrameState *sprite)
{
    TakoMinigameState *controller;
    TakoProjectileBody projectile;
    TakoRoundTiming *round;
    TakoThrowTiming *effect_entry;
    u16 controller_flags;
    s32 target_mode;
    s32 i;
    s32 rise_z;
    s32 sink_z;
    s32 next_z;
    s32 x;
    u32 random;
    s32 rise_y_offset;
    s32 sink_y_offset;
    s32 sink_base_x;
    s32 particle_y;
    s32 target_y;

    controller = target->parent;

    if (target->flags & TAKO_TARGET_DARKEN) {
        if (sprite->color.c.r != 0) {
            sprite->color.word += 0xFFFEFEFF;
        }
    }

    controller_flags = controller->flags;
    controller->flags = controller_flags | TAKO_GAME_TARGET_ALIVE;
    if (target->flags & TAKO_TARGET_SHOT_ALIVE) {
        controller->flags = controller_flags | TAKO_GAME_TARGET_ALIVE | TAKO_GAME_SHOT_ALIVE;
    }

    old_minigame_advance_sprite_animation_and_textures(sprite);

    if (target->flags & TAKO_TARGET_THROWING) {
        if (sprite->frame_entry == old_tako_idle_sprite_entries) {
            old_minigame_select_record_entry_and_value(sprite, old_tako_target_throw_frames, 0);
        }
    }

    if (sprite->flags & SPRITE_ANIM_DONE) {
        old_minigame_select_record_entry_and_value(sprite, old_tako_idle_sprite_entries, 0);
    }

    target_mode = target->state;
    switch (target_mode) {
    case TAKO_TARGET_COME_UP:
        rise_z = position->z.v;
        if (rise_z > 0) {
            i = 3;
            position->z.v = rise_z + position->velocity_z.v;
            rise_y_offset = 0x80000;
            while (i >= 0) {
                i--;
                x = old_minigame_rand() & 0xFF;
                x -= 0x80;
                x <<= 14;
                x += position->x.v;
                random = old_minigame_rand();
                particle_y = position->y.v;
                particle_y += rise_y_offset;
                old_tako_create_tinted_particle(COLOR_NEUTRAL, x, particle_y,
                              (random & 0xF) << 16);
            }
            break;
        }
        position->z.v = 0;
        position->velocity_z.v = 0;
        target->state = TAKO_TARGET_READY;
        break;

    case TAKO_TARGET_READY:
        if (!(controller->flags & TAKO_GAME_THROW)) {
            break;
        }
        round = &old_tako_timing_table[controller->timing_pattern][controller->round];
        effect_entry = &round->throws[target->throw_index];
        projectile.timer = effect_entry->timer;
        projectile.velocity_x = effect_entry->velocity_x;
        projectile.acceleration_x = effect_entry->acceleration_x;
        projectile.phase = TAKO_SHOT_WIND_UP;
        projectile.flags = 0;
        projectile.target = target;
        old_tako_create_projectile(&projectile, position->y.v, 0);
        break;

    case TAKO_TARGET_WAIT:
        target->timer--;
        if (target->timer > 0) {
            break;
        }
        if (target->throw_index == TAKO_THROW_RED_TRAIL) {
            old_tako_create_timed_sound(0x5A);
        }
        position->velocity_z.v = WORLD_UNITS(4);
        target->state = TAKO_TARGET_SINK;
        break;

    case TAKO_TARGET_SINK:
        sink_z = position->z.v;
        if (sink_z <= 0x7FFFFF) {
            next_z = sink_z + position->velocity_z.v;
            position->z.v = next_z;
            if (next_z <= 0x3FFFFF) {
                i = 3;
                sink_base_x = 0x05600000;
                sink_y_offset = 0x80000;
                for (; i >= 0; i--) {
                    u32 colour;
                    s32 pos_x;
                    u32 particle_z;

                    x = old_minigame_rand() & 0xFF;
                    x -= 0x80;
                    x <<= 14;
                    x += sink_base_x;
                    random = old_minigame_rand();
                    colour = COLOR_NEUTRAL;
                    pos_x = x;
                    particle_z = (random & 0xF) << 16;
                    target_y = position->y.v;
                    old_tako_create_tinted_particle(colour, pos_x, target_y + sink_y_offset, particle_z);
                }
            }
        } else {
            target->timer = 2;
            target->state = TAKO_TARGET_REMOVE;
        }
        break;

    case TAKO_TARGET_REMOVE:
        target->timer--;
        if (target->timer > 0) {
            break;
        }
        old_minigame_unlink_scene_list_node(&target->scene);
        {
            u16 *flags = &NODE_HEADER(target)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }

cleanup:
    target->flags &= 0xFFFF & ~TAKO_TARGET_DARKEN;
}
