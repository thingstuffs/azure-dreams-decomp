#include "common.h"
#include "town/scene/collection.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_state.h"
#include "town/scene/animation.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/animation/score_motion_data.h"

#include "town/scene/value_total_data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Bounces a pickup, applies its reward on a successful position test, and handles blinking and removal. */
void old_wheel_update_bouncing_pickup(BouncingScoreBody *st, ObjectPosition *motion, SpriteFrameState *sprite)
{
    BettingGame *entity;
    s16 dispatch_a1;
    TownRewardValues choices;
    s32 value;
    u16 *node_flags;
    s16 *state_slot;

    entity = st->entity;
    choices = bouncing_score_pickup_reward_units;

    dispatch_a1 = 1;

    if (entity->flags & WHEEL_BET_COUNTED) {
        state_slot = &st->state;
        *state_slot = WHEEL_COIN_GONE;
    }

    value = st->state;
    switch (value) {

    case WHEEL_COIN_STACKED:
    {
        u16 flags;
        s32 quotient;
        s32 call_a0;
        u32 step_result;
        s32 threshold;

        switch (st->kind) {
        default:
            break;
        case 1:
            dispatch_a1 = 10;
            break;
        case 2:
            dispatch_a1 = 100;
            break;
        }

        call_a0 = (s16)entity->bet_units;
        call_a0 /= dispatch_a1;
        quotient = call_a0 / 10;
        step_result = quotient * 10;
        threshold = st->threshold;
        quotient = call_a0 - step_result;

        if (threshold < quotient) {
            flags = sprite->flags & ~SPRITE_HIDDEN;
        } else {
            flags = sprite->flags | SPRITE_HIDDEN;
        }
        sprite->flags = flags;
        st->scene_active = 0;
        return;
    }

    case WHEEL_COIN_THROWN:
        sprite->frame_entry = score_sprite_handler_address;
        sprite->source = score_sprite_initial_value[0];
        sprite->frame_index = 0;
        sprite->frame_ticks = rand_80071494() & 3;
        sprite->flags &= ~SPRITE_HIDDEN;

        value = st->kind;
        if (value == 0) {
            sprite->clut += 5;
            st->scene_active = 0;
            st->state = WHEEL_COIN_FLIES;
        } else if (value == 1) {
            sprite->clut -= 5;
            st->scene_active = 0;
            st->state = WHEEL_COIN_FLIES;
        } else {
            st->scene_active = 0;
            st->state = WHEEL_COIN_FLIES;
        }

    /* fallthrough */
    case WHEEL_COIN_FLIES:
        advance_sprite_animation_and_textures_8003EA54(sprite);
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v += WORLD_UNITS(3);
        st->timer--;
        if (st->timer > 0) {
            return;
        }

        motion->z.v = WORLD_UNITS(-64);
        motion->velocity_z.v = ((rand_80071494() & 0xff) << 11) - 0x180000;
        st->timer = (rand_80071494() & 0xf) + 30;
        st->state = WHEEL_COIN_BOUNCES;
        return;

    case WHEEL_COIN_BOUNCES:
    {
        s32 floor;
        s32 z;
        advance_sprite_animation_and_textures_8003EA54(sprite);
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v += WORLD_UNITS(3);
        z = motion->z.v;
        floor = -0x400000;
        if (z > floor) {
            motion->z.v = floor;
            motion->velocity_z.v = (-motion->velocity_z.v) >> 1;
        }
        if (offset_boxes_overlap_80240810(score_sprite_bounds, motion, devkit_view_reference_bounds, &town_motion_state)) {
            s32 product;
            s32 choice;
            product = st->kind;
            choice = choices.values[product];
            product = choice * 125;
            scene_value_total = product * 8 + scene_value_total;
            state_slot = &st->state;
            *state_slot = WHEEL_COIN_GONE;
        }
        st->timer--;
        if (st->timer > 0) {
            return;
        }
        st->timer = 180;
        st->state = WHEEL_COIN_LIES;
        sprite->source = score_object_images[st->kind];
        sprite->clut = 0;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        motion->z.v = floor;
        return;
    }

    case WHEEL_COIN_LIES:
        if (offset_boxes_overlap_80240810(score_sprite_bounds, motion, devkit_view_reference_bounds, &town_motion_state)) {
            s32 product;
            s32 choice;
            product = st->kind;
            choice = choices.values[product];
            product = choice * 125;
            scene_value_total = product * 8 + scene_value_total;
            state_slot = &st->state;
            *state_slot = WHEEL_COIN_GONE;
        }
        st->timer--;
        if (st->timer > 0) {
            return;
        }
        st->timer = 31;
        st->state = WHEEL_COIN_BLINKS;
        return;

    case WHEEL_COIN_BLINKS:
    {
        u32 step_result;
        if ((st->timer >> 2) & 1) {
            step_result = sprite->flags | SPRITE_HIDDEN;
        } else {
            step_result = sprite->flags & ~SPRITE_HIDDEN;
        }
        sprite->flags = step_result;
        if (offset_boxes_overlap_80240810(score_sprite_bounds, motion, devkit_view_reference_bounds, &town_motion_state)) {
            s32 product;
            s32 choice;
            product = st->kind;
            choice = choices.values[product];
            product = choice * 125;
            scene_value_total = product * 8 + scene_value_total;
            state_slot = &st->state;
            *state_slot = WHEEL_COIN_GONE;
        }
        st->timer--;
        if (st->timer > 0) {
            return;
        }
        state_slot = &st->state;
        *state_slot = WHEEL_COIN_GONE;
        return;
    }

    case WHEEL_COIN_GONE:
        unlink_scene_list_node_8023FB18(&st->work[0]);
        node_flags = &NODE_HEADER(st)->flags;
        *node_flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        return;

    default:
        return;
    }
}
