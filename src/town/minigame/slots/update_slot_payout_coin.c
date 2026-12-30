#include "common.h"
#include "shared/game_state.h"
#include "town/system/collision/collider_overlap_tests.h"
#include "town/minigame.h"
#include "town/minigame/pickup_bounds_data.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"
#include "shared/town_state.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/player/initialize_scene_for_mode.h"


/* Runs a coin that the slot machine pays out: it falls, bounces, lies and blinks away. From its last bounces on the
 * player can pick it up, for 100, 1,000 or 10,000. */
void update_slot_payout_coin(SlotPayoutBody *pickup, ObjectPosition *motion, SpriteFrameState *sprite)
{
    int reward_values[3] = { 1, 10, 100 };
    SpritePartCommand *idle_frame;
    s32 reward_amount;
    s32 reward_hundreds;
    s32 sprite_flags;


    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    pickup->machine->win_flags |= SLOTS_COIN_ALIVE;

    switch (pickup->state) {
    case SLOT_COIN_FALLS:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += WORLD_UNITS(4);
        pickup->scene.active = 0;
        if (motion->z.v < 0) {
            return;
        }
        SD_Call(AUDIO_ITEM_EFFECT_OR_BOUNCE);
        motion->z.v = 0;
        pickup->timer = 15;
        motion->velocity_x.v = ((rand() % 320) - 64) << 12;
        motion->velocity_y.v = (rand() % 96 + 128) << 12;
        motion->velocity_z.v = WORLD_UNITS(-16);
        pickup->state++;
        return;

    case SLOT_COIN_BOUNCES_AWAY:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += WORLD_UNITS(4);
        pickup->timer--;
        if (motion->z.v < 0) {
            return;
        }
        SD_Call(AUDIO_ITEM_EFFECT_OR_BOUNCE);
        if (pickup->timer > 0) {
            motion->z.v = 0;
            motion->velocity_z.v = -motion->velocity_z.v;
            return;
        }
        motion->z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        motion->velocity_z.v = ((rand() & 0xFF) << 11) - 0x150000;
        pickup->timer = (rand() & 0xF) + 30;
        pickup->state++;
        return;

    case SLOT_COIN_SETTLES:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += WORLD_UNITS(3);
        pickup->timer--;
        if (motion->z.v >= 0) {
            motion->z.v = 0;
            if (pickup->timer < 0) {
                idle_frame = pickup_denomination_sprites[pickup->place];
                sprite->clut = 0;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->source = idle_frame;
                motion->velocity_z.v = 0;
                pickup->timer = 150;
                pickup->state++;
            } else {
                motion->velocity_z.v = -motion->velocity_z.v >> 1;
            }
        }
        if (offset_boxes_overlap(minigame_pickup_bounds, motion, &view_reference_bounds, &view_reference_entity) == 0) {
            return;
        }
        SD_Call(AUDIO_COINS);
        reward_hundreds = reward_values[pickup->place];

        {
            s32 town_money, collected_total;
            reward_amount = reward_hundreds * 100;
            town_money = GAME_STATE->town_money;
            collected_total = pickup_reward_total[0];
            GAME_STATE->town_money = town_money + reward_amount;
            pickup_reward_total[0] = collected_total + reward_amount;
        }
        pickup->state = SLOT_COIN_GONE;
        return;


    case SLOT_COIN_LIES:
        pickup->timer--;
        if (pickup->timer < 0) {
            pickup->timer = 31;
            pickup->state++;
        }
        if (offset_boxes_overlap(minigame_pickup_bounds, motion, &view_reference_bounds, &view_reference_entity) == 0) {
            return;
        }
        SD_Call(AUDIO_COINS);
        reward_hundreds = reward_values[pickup->place];
        {
            s32 town_money, collected_total;
            reward_amount = reward_hundreds * 100;
            town_money = GAME_STATE->town_money;
            collected_total = pickup_reward_total[0];
            GAME_STATE->town_money = town_money + reward_amount;
            pickup_reward_total[0] = collected_total + reward_amount;
        }
        pickup->state = SLOT_COIN_GONE;
        return;

    case SLOT_COIN_BLINKS:
        if (offset_boxes_overlap(minigame_pickup_bounds, motion, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(AUDIO_COINS);
            reward_amount = reward_values[pickup->place] * 100;
            GAME_STATE->town_money += reward_amount;
            pickup_reward_total[0] += reward_amount;
            pickup->state = SLOT_COIN_GONE;
        }
        if ((pickup->timer >> 2) & 1) {
            sprite_flags = sprite->flags | SPRITE_HIDDEN;
        } else {
            sprite_flags = sprite->flags & ~SPRITE_HIDDEN;
        }
        sprite->flags = sprite_flags;
        pickup->timer--;
        if (pickup->timer > 0) {
            return;
        }
        pickup->state = SLOT_COIN_GONE;
        return;

    case SLOT_COIN_GONE:
        unlink_scene_list_node(&pickup->scene);
        ((NODE_HEADER(pickup))->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
