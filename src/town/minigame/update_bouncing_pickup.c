#include "common.h"
#include "shared/game_state.h"
#include "town/system/collision/collider_overlap_tests.h"
#include "town/minigame.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"
#include "shared/town_state.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/scene/animation.h"
#include "town/scene/object.h"
#include "town/minigame/pickup_data.h"
#include "town/minigame/source_bounds_data.h"
#include "town/data.h"
#include "town/player/initialize_scene_for_mode.h"
#include "shared/sprite_source.h"

/* Updates a bouncing pickup, awards its value on collection, and expires it. */
void update_bouncing_pickup(BettingCoin *pickup, ObjectPosition *position, SpriteFrameState *sprite) {
    BettingGame *betting_game = pickup->game;
    int reward_hundreds[WHEEL_COIN_KIND_COUNT] = { 1, 10, 100 };
    s16 timer;
    s32 divisor_digit_or_reward = 1;

    if (betting_game->flags & WHEEL_BET_COUNTED) {
        pickup->state = WHEEL_COIN_RETIRE;
    }

    switch (pickup->state) {

    case WHEEL_COIN_SHOW_COUNT:
    {
        s32 denomination;
        s32 scaled_count;

        denomination = pickup->kind;
        switch (denomination) {
        case WHEEL_COIN_TENS:
            divisor_digit_or_reward = 10;
            break;
        case WHEEL_COIN_HUNDREDS:
            divisor_digit_or_reward = 100;
            break;
        default:
            break;
        }
        scaled_count = betting_game->bet_units / divisor_digit_or_reward;
        divisor_digit_or_reward = scaled_count % 10;
        if (pickup->stack_index < divisor_digit_or_reward) {
            sprite->flags &= ~SPRITE_HIDDEN;
        } else {
            sprite->flags |= SPRITE_HIDDEN;
        }
        pickup->scene.active = 0;
        return;
    }

    case WHEEL_COIN_SET_FRAMES:
    {
        s32 denomination;

        sprite->frame_entry = bouncing_pickup_frames;
        sprite->source = bouncing_pickup_frames[0].source;
        sprite->frame_index = 0;
        sprite->frame_ticks = rand() & 3;
        sprite->flags &= ~SPRITE_HIDDEN;
        denomination = pickup->kind;
        if (denomination == WHEEL_COIN_ONES) {
            sprite->clut += 5;
        } else if (denomination == WHEEL_COIN_TENS) {
            sprite->clut -= 5;
        }
        pickup->scene.active = 0;
        pickup->state = WHEEL_COIN_FALL;
    }

    /* fallthrough */
    case WHEEL_COIN_FALL:
        advance_sprite_animation_and_textures(sprite);
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        position->velocity_z.v += WORLD_UNITS(3);
        timer = --pickup->timer;
        if (timer > 0) {
            return;
        }
        SD_Call(AUDIO_ITEM_EFFECT_OR_BOUNCE);
        position->z.v = WORLD_UNITS(-64);
        position->velocity_z.v = ((rand() & 0xFF) << 11) + (-0x180000);
        pickup->timer = (rand() & 0xF) + 30;
        pickup->state = WHEEL_COIN_BOUNCE;
        return;

    case WHEEL_COIN_BOUNCE:
    {
        s32 floor_z = -0x400000;
        SpritePartCommand *rest_source;

        advance_sprite_animation_and_textures(sprite);
        position->z.v += position->velocity_z.v;
        position->velocity_z.v += WORLD_UNITS(3);
        if (floor_z < position->z.v) {
            SD_Call(AUDIO_ITEM_EFFECT_OR_BOUNCE);
            position->z.v = floor_z;
            position->velocity_z.v = -position->velocity_z.v >> 1;
        }
        if (offset_boxes_overlap(casino_pickup_bounds, position, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(AUDIO_COINS);
            divisor_digit_or_reward = reward_hundreds[pickup->kind] * 100;
            GAME_STATE->town_money += divisor_digit_or_reward;
            pickup_reward_total[0] += divisor_digit_or_reward;
            pickup->state = WHEEL_COIN_RETIRE;
        }
        timer = --pickup->timer;
        if (timer > 0) {
            return;
        }
        pickup->timer = 180;
        pickup->state = WHEEL_COIN_REST;
        rest_source = minigame_pickup_sprite_sources[pickup->kind];
        sprite->clut = 0;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->source = rest_source;
        position->z.v = floor_z;
        return;
    }

    case WHEEL_COIN_REST:
        if (offset_boxes_overlap(casino_pickup_bounds, position, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(AUDIO_COINS);
            divisor_digit_or_reward = reward_hundreds[pickup->kind] * 100;
            GAME_STATE->town_money += divisor_digit_or_reward;
            pickup_reward_total[0] += divisor_digit_or_reward;
            pickup->state = WHEEL_COIN_RETIRE;
        }
        timer = --pickup->timer;
        if (timer > 0) {
            return;
        }
        pickup->timer = 31;
        pickup->state = WHEEL_COIN_BLINK;
        return;

    case WHEEL_COIN_BLINK:
        if ((pickup->timer >> 2) & 1) {
            sprite->flags |= SPRITE_HIDDEN;
        } else {
            sprite->flags &= ~SPRITE_HIDDEN;
        }
        if (offset_boxes_overlap(casino_pickup_bounds, position, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(AUDIO_COINS);
            divisor_digit_or_reward = reward_hundreds[pickup->kind] * 100;
            GAME_STATE->town_money += divisor_digit_or_reward;
            pickup_reward_total[0] += divisor_digit_or_reward;
            pickup->state = WHEEL_COIN_RETIRE;
        }
        timer = --pickup->timer;
        if (timer > 0) {
            return;
        }
        pickup->state = WHEEL_COIN_RETIRE;
        return;

    case WHEEL_COIN_RETIRE:
        unlink_scene_list_node(&pickup->scene);
        ((NODE_HEADER(pickup))->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;

        return;
    }
}
