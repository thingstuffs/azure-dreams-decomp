/* Coins on the old wheel show the bet in stacks or bounce out as prizes the player can collect. */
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

static __inline__ void mark_old_wheel_coin_removed(u16 *flags) {
    *flags |= NODE_REMOVE;
    scene_object_flags |= OBJECT_REMOVE_PENDING;
}

static __inline__ void retire_wheel_coin(s16 *state) {
    *state = WHEEL_COIN_RETIRE;
}

/* Bounces a pickup, applies its reward on a successful position test, and handles blinking and removal. */
void old_wheel_update_bouncing_pickup(BettingCoin *coin, ObjectPosition *position, SpriteFrameState *sprite) {
    BettingGame *wheel_game;
    s32 place_value;
    s32 digit;
    TownRewardValues rewards_by_kind;
    s32 state;
    s32 coin_kind;

    wheel_game = coin->game;
    rewards_by_kind = bouncing_score_pickup_reward_units;

    place_value = 1;

    if (wheel_game->flags & WHEEL_BET_COUNTED) {
        retire_wheel_coin(&coin->state);
    }

    state = coin->state;
    switch (state) {

    case WHEEL_COIN_SHOW_COUNT: {
        s32 scaled_count;

        switch (coin->kind) {
        default:
            break;
        case WHEEL_COIN_TENS:
            place_value = 10;
            break;
        case WHEEL_COIN_HUNDREDS:
            place_value = 100;
            break;
        }

        scaled_count = wheel_game->bet_units / place_value;
        digit = scaled_count % 10;
        if (coin->stack_index < digit) {
            sprite->flags &= ~SPRITE_HIDDEN;
        } else {
            sprite->flags |= SPRITE_HIDDEN;
        }
        coin->scene.active = 0;
        return;
    }

    case WHEEL_COIN_SET_FRAMES:
        sprite->frame_entry = old_coin_animation_frames;
        sprite->source = score_sprite_initial_value[0];
        sprite->frame_index = 0;
        sprite->frame_ticks = old_minigame_rand() & 3;
        sprite->flags &= ~SPRITE_HIDDEN;

        coin_kind = coin->kind;
        if (coin_kind == WHEEL_COIN_ONES) {
            sprite->clut += 5;
        } else if (coin_kind == WHEEL_COIN_TENS) {
            sprite->clut -= 5;
        }
        coin->scene.active = 0;
        coin->state = WHEEL_COIN_FALL;

    /* fallthrough */
    case WHEEL_COIN_FALL:
        old_minigame_advance_sprite_animation_and_textures(sprite);
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        position->velocity_z.v += WORLD_UNITS(3);
        coin->timer--;
        if (coin->timer > 0) {
            return;
        }

        position->z.v = WORLD_UNITS(-64);
        position->velocity_z.v = ((old_minigame_rand() & 0xff) << 11) - 0x180000;
        coin->timer = (old_minigame_rand() & 0xf) + 30;
        coin->state = WHEEL_COIN_BOUNCE;
        return;

    case WHEEL_COIN_BOUNCE: {
        s32 floor;
        s32 z;
        old_minigame_advance_sprite_animation_and_textures(sprite);
        position->z.v += position->velocity_z.v;
        position->velocity_z.v += WORLD_UNITS(3);
        z = position->z.v;
        floor = WORLD_UNITS(-64);
        if (z > floor) {
            position->z.v = floor;
            position->velocity_z.v = (-position->velocity_z.v) >> 1;
        }
        if (old_minigame_offset_boxes_overlap(old_wheel_pickup_bounds, position, &devkit_view_reference_bounds,
                                              &town_motion_state)) {
            s32 product;
            s32 kind;
            s32 reward_units;
            kind = coin->kind;
            reward_units = rewards_by_kind.reward_thousands_by_kind[kind];
            product = reward_units * 125;
            scene_value_total = product * 8 + scene_value_total;
            retire_wheel_coin(&coin->state);
        }
        coin->timer--;
        if (coin->timer > 0) {
            return;
        }
        coin->timer = 180;
        coin->state = WHEEL_COIN_REST;
        sprite->source = score_object_images[coin->kind];
        sprite->clut = 0;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        position->z.v = floor;
        return;
    }

    case WHEEL_COIN_REST:
        if (old_minigame_offset_boxes_overlap(old_wheel_pickup_bounds, position, &devkit_view_reference_bounds,
                                              &town_motion_state)) {
            s32 product;
            s32 kind;
            s32 reward_units;
            kind = coin->kind;
            reward_units = rewards_by_kind.reward_thousands_by_kind[kind];
            product = reward_units * 125;
            scene_value_total = product * 8 + scene_value_total;
            retire_wheel_coin(&coin->state);
        }
        coin->timer--;
        if (coin->timer > 0) {
            return;
        }
        coin->timer = 31;
        coin->state = WHEEL_COIN_BLINK;
        return;

    case WHEEL_COIN_BLINK:
        if ((coin->timer >> 2) & 1) {
            sprite->flags |= SPRITE_HIDDEN;
        } else {
            sprite->flags &= ~SPRITE_HIDDEN;
        }
        if (old_minigame_offset_boxes_overlap(old_wheel_pickup_bounds, position, &devkit_view_reference_bounds,
                                              &town_motion_state)) {
            s32 product;
            s32 kind;
            s32 reward_units;
            kind = coin->kind;
            reward_units = rewards_by_kind.reward_thousands_by_kind[kind];
            product = reward_units * 125;
            scene_value_total = product * 8 + scene_value_total;
            retire_wheel_coin(&coin->state);
        }
        coin->timer--;
        if (coin->timer > 0) {
            return;
        }
        retire_wheel_coin(&coin->state);
        return;

    case WHEEL_COIN_RETIRE:
        old_minigame_unlink_scene_list_node(&coin->scene);
        mark_old_wheel_coin_removed(&NODE_HEADER(coin)->flags);
        return;

    default:
        return;
    }
}
