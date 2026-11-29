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

extern CollisionBounds view_reference_bounds;


extern TownRewardValues D_80020278;
extern s32 pickup_denomination_sprites[];

/* Updates a bouncing pickup, awards its value on collision, and expires it. */
void update_bouncing_pickup_after_hit(BouncingPickupAfterHitObject *object, ObjectPosition *motion, SpriteFrameState *sprite)
{
    TownRewardValues reward_values;
    s16 state;
    s32 sprite_data;
    s32 reward_amount;
    s32 reward_units;
    u32 collision_addr;

    reward_values = D_80020278;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    object->slot_state->flags |= 2;

    state = object->state.s;
    switch (state) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += 0x40000;
        object->scene.active = 0;
        if (motion->z.v < 0) {
            return;
        }
        SD_Call(0x501);
        motion->z.v = 0;
        object->timer.s = 15;
        motion->velocity_x.v = ((rand() % 320) - 64) << 12;
        motion->velocity_y.v = (rand() % 96 + 128) << 12;
        motion->velocity_z.v = 0xFFF00000;
        object->state.u++;
        return;

    case 1:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += 0x40000;
        object->timer.u--;
        if (motion->z.v < 0) {
            return;
        }
        SD_Call(0x501);
        if (object->timer.s > 0) {
            motion->z.v = 0;
            motion->velocity_z.v = -motion->velocity_z.v;
            return;
        }
        motion->z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        motion->velocity_z.v = ((rand() & 0xFF) << 11) - 0x150000;
        object->timer.s = (rand() & 0xF) + 30;
        object->state.u++;
        return;

    case 2:
        advance_sprite_animation_and_textures(sprite);
        motion->velocity_z.v += 0x30000;
        object->timer.u--;
        collision_addr = 0x80020000;
        if (motion->z.v >= 0) {
            motion->z.v = 0;
            if (object->timer.s < 0) {
                sprite_data = pickup_denomination_sprites[object->denomination];
                sprite->clut = 0;
                sprite->unk_04 = 0;
                sprite->frame_ticks = 0;
                sprite->source = sprite_data;
                motion->velocity_z.v = 0;
                object->timer.s = 150;
                object->state.u++;
            } else {
                motion->velocity_z.v = -motion->velocity_z.v >> 1;
            }
        }
        collision_addr = (u32)&minigame_pickup_bounds;
        if (offset_boxes_overlap((void *)collision_addr, motion, &view_reference_bounds, &view_reference_entity) == 0) {
            return;
        }
        SD_Call(0x516);
        {
            reward_units = reward_values.values[object->denomination];

            {
                s32 reward_total, collected_total;
                reward_amount = reward_units * 100;
                reward_total = GAME_STATE->town_money;
                collected_total = pickup_reward_total[0];
                GAME_STATE->town_money = reward_total + reward_amount;
                pickup_reward_total[0] = collected_total + reward_amount;
            }
            object->state.s = 255;
            return;

        }

    case 3:
        object->timer.u--;
        if (object->timer.s < 0) {
            object->timer.s = 31;
            object->state.u++;
        }
        if (offset_boxes_overlap(minigame_pickup_bounds, motion, &view_reference_bounds, &view_reference_entity) == 0) {
            return;
        }
        SD_Call(0x516);
        reward_units = reward_values.values[object->denomination];
        {
            s32 reward_total, collected_total;
            reward_amount = reward_units * 100;
            reward_total = GAME_STATE->town_money;
            collected_total = pickup_reward_total[0];
            GAME_STATE->town_money = reward_total + reward_amount;
            pickup_reward_total[0] = collected_total + reward_amount;
        }
        object->state.s = 255;
        return;

    case 4:
        if (offset_boxes_overlap(minigame_pickup_bounds, motion, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(0x516);
            reward_amount = reward_values.values[object->denomination] * 100;
            GAME_STATE->town_money += reward_amount;
            pickup_reward_total[0] += reward_amount;
            object->state.s = 255;
        }
        {
            s32 sprite_flags;
            if ((object->timer.u >> 2) & 1) {
                sprite_flags = sprite->flags | 0x80;
            } else {
                sprite_flags = sprite->flags & 0xFF7F;
            }
            sprite->flags = sprite_flags;
        }
        object->timer.u--;
        if (object->timer.s > 0) {
            return;
        }
        object->state.s = 255;
        return;

    case 255:
        unlink_scene_list_node(&object->scene);
        (((ObjectNodeHeader *)object - 1)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
