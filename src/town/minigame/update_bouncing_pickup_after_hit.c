#include "common.h"
#include "shared/game_state.h"
#include "town/scene/active_object_overlap_g00529.h"
#include "town/minigame.h"
#include "town/minigame/pickup_bounds_data.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "shared/town_state.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/player/initialize_scene_for_mode.h"




/* Updates a bouncing pickup, awards its value on collision, and expires it. */
void update_bouncing_pickup_after_hit(BouncingPickupAfterHitObject *pickup, ObjectPosition *motion, SpriteFrameState *sprite)
{
    TownRewardValues reward_values;
    s32 sprite_data;
    s32 reward_amount;
    s32 reward_units;
    u32 collision_addr;
    s32 sprite_flags;

    reward_values = bouncing_pickup_after_hit_reward_units;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    pickup->slot_state->win_flags |= 2;

    switch (pickup->state) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += 0x40000;
        pickup->scene.active = 0;
        if (motion->z.v < 0) {
            return;
        }
        SD_Call(0x501);
        motion->z.v = 0;
        pickup->timer = 15;
        motion->velocity_x.v = ((rand() % 320) - 64) << 12;
        motion->velocity_y.v = (rand() % 96 + 128) << 12;
        motion->velocity_z.v = -0x100000;
        pickup->state++;
        return;

    case 1:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += 0x40000;
        pickup->timer--;
        if (motion->z.v < 0) {
            return;
        }
        SD_Call(0x501);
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

    case 2:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += 0x30000;
        pickup->timer--;
        collision_addr = 0x80020000;
        if (motion->z.v >= 0) {
            motion->z.v = 0;
            if (pickup->timer < 0) {
                sprite_data = pickup_denomination_sprites[pickup->denomination];
                sprite->clut = 0;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->source = sprite_data;
                motion->velocity_z.v = 0;
                pickup->timer = 150;
                pickup->state++;
            } else {
                motion->velocity_z.v = -motion->velocity_z.v >> 1;
            }
        }
        collision_addr = (u32)&minigame_pickup_bounds;
        if (offset_boxes_overlap((void *)collision_addr, motion, &view_reference_bounds, &view_reference_entity) == 0) {
            return;
        }
        SD_Call(0x516);
        reward_units = reward_values.values[pickup->denomination];

        {
            s32 reward_total, collected_total;
            reward_amount = reward_units * 100;
            reward_total = GAME_STATE->town_money;
            collected_total = pickup_reward_total[0];
            GAME_STATE->town_money = reward_total + reward_amount;
            pickup_reward_total[0] = collected_total + reward_amount;
        }
        pickup->state = 255;
        return;


    case 3:
        pickup->timer--;
        if (pickup->timer < 0) {
            pickup->timer = 31;
            pickup->state++;
        }
        if (offset_boxes_overlap(minigame_pickup_bounds, motion, &view_reference_bounds, &view_reference_entity) == 0) {
            return;
        }
        SD_Call(0x516);
        reward_units = reward_values.values[pickup->denomination];
        {
            s32 reward_total, collected_total;
            reward_amount = reward_units * 100;
            reward_total = GAME_STATE->town_money;
            collected_total = pickup_reward_total[0];
            GAME_STATE->town_money = reward_total + reward_amount;
            pickup_reward_total[0] = collected_total + reward_amount;
        }
        pickup->state = 255;
        return;

    case 4:
        if (offset_boxes_overlap(minigame_pickup_bounds, motion, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(0x516);
            reward_amount = reward_values.values[pickup->denomination] * 100;
            GAME_STATE->town_money += reward_amount;
            pickup_reward_total[0] += reward_amount;
            pickup->state = 255;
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
        pickup->state = 255;
        return;

    case 255:
        unlink_scene_list_node(&pickup->scene);
        ((NODE_HEADER(pickup))->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
