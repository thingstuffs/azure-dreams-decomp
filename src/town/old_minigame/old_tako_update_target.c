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

/* A target of the older tako game: runs its modes and creates its particles. */
void old_tako_update_target(RisingScorePanel *panel, ObjectPosition *position, SpriteFrameState *sprite)
{
    TownScoreCounterBody *base;
    RisingEffectObject local;
    ScoreTimingStep *cell;
    ScoreColumnMotion *record;
    u16 bits;
    s32 dispatch;
    s32 i;
    s32 value0;
    s32 value;
    s32 next_value;
    s32 x;
    u32 random;
    s32 case_0_height;
    s32 case_3_height;
    s32 position_base;
    s32 height0;
    s32 height_raw;

    base = panel->parent;

    if (panel->flags & TAKO_TARGET_DARKEN) {
        if (sprite->color.c.r != 0) {
            sprite->color.word += 0xFFFEFEFF;
        }
    }

    bits = base->flags;
    base->flags = bits | TAKO_GAME_TARGET_ALIVE;
    if (panel->flags & TAKO_TARGET_SHOT_ALIVE) {
        base->flags = bits | TAKO_GAME_TARGET_ALIVE | TAKO_GAME_SHOT_ALIVE;
    }

    advance_sprite_animation_and_textures_8003EA54(sprite);

    if (panel->flags & TAKO_TARGET_THROWING) {
        if (sprite->frame_entry == old_tako_idle_sprite_entries) {
            select_record_entry_and_value_80034A1C(sprite, old_tako_target_throw_frames, 0);
        }
    }

    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value_80034A1C(sprite, old_tako_idle_sprite_entries, 0);
    }

    dispatch = panel->mode;
    switch (dispatch) {
    case TAKO_TARGET_COME_UP:
        value0 = position->z.v;
        if (value0 > 0) {
            i = 3;
            position->z.v = value0 + position->velocity_z.v;
            case_0_height = 0x80000;
            while (i >= 0) {
                i--;
                x = rand_80071494() & 0xFF;
                x -= 0x80;
                x <<= 14;
                x += position->x.v;
                random = rand_80071494();
                height0 = position->y.v;
                height0 += case_0_height;
                old_tako_create_tinted_particle(COLOR_NEUTRAL, x, height0,
                              (random & 0xF) << 16);
            }
            break;
        }
        position->z.v = 0;
        position->velocity_z.v = 0;
        panel->mode = TAKO_TARGET_READY;
        break;

    case TAKO_TARGET_READY:
        if (!(base->flags & TAKO_GAME_THROW)) {
            break;
        }
        cell = &old_tako_timing_table[base->timing_pattern][base->round];
        record = &cell->columns[panel->column];
        local.timer = record->timer;
        local.velocity_x = record->velocity_x;
        local.accel_x = record->accel_x;
        local.mode = 0;
        local.flags = 0;
        local.thrower = panel;
        old_tako_create_projectile(&local, position->y.v, 0);
        break;

    case TAKO_TARGET_WAIT:
        panel->timer--;
        if (panel->timer > 0) {
            break;
        }
        if (panel->column == 0) {
            old_tako_create_timed_sound(0x5A);
        }
        position->velocity_z.v = WORLD_UNITS(4);
        panel->mode = TAKO_TARGET_SINK;
        break;

    case TAKO_TARGET_SINK:
        value = position->z.v;
        if (value <= 0x7FFFFF) {
            next_value = value + position->velocity_z.v;
            position->z.v = next_value;
            if (next_value <= 0x3FFFFF) {
                i = 3;
                position_base = 0x05600000;
                case_3_height = 0x80000;
                for (; i >= 0; i--) {
                    u32 colour;
                    s32 pos_x;
                    u32 spin;

                    x = rand_80071494() & 0xFF;
                    x -= 0x80;
                    x <<= 14;
                    x += position_base;
                    random = rand_80071494();
                    colour = COLOR_NEUTRAL;
                    pos_x = x;
                    spin = (random & 0xF) << 16;
                    height_raw = position->y.v;
                    old_tako_create_tinted_particle(colour, pos_x, height_raw + case_3_height, spin);
                }
            }
        } else {
            panel->timer = 2;
            panel->mode = TAKO_TARGET_REMOVE;
        }
        break;

    case TAKO_TARGET_REMOVE:
        panel->timer--;
        if (panel->timer > 0) {
            break;
        }
        unlink_scene_list_node_8023FB18(&panel->scene[0]);
        {
            u16 *flags = &NODE_HEADER(panel)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }

cleanup:
    panel->flags &= 0xFFFF & ~TAKO_TARGET_DARKEN;
}
