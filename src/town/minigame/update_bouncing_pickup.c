#include "common.h"
#include "shared/game_state.h"
#include "town/scene/active_object_overlap_g00529.h"
#include "town/minigame.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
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
void update_bouncing_pickup(minigame_pickup_source *pickup, ObjectPosition *motion, SpriteFrameState *sprite)
{
    TownEffect *source_object = pickup->owner;
    int reward_units[3] = { 1, 10, 100 };
    s16 timer;
    s32 reward = 1;

    if (source_object->flags & WHEEL_BET_COUNTED) {
        pickup->kind = PICKUP_RETIRE;
    }

    switch (pickup->kind) {

    case PICKUP_SHOW_COUNT:
    {
        s32 denomination;
        s32 scaled_count;

        denomination = pickup->x;
        switch (denomination) {
        case 1:
            reward = 10;
            break;
        case 2:
            reward = 100;
            break;
        default:
            break;
        }
        scaled_count = source_object->ticks / reward;
        reward = scaled_count % 10;
        if (pickup->y < reward) {
            sprite->flags &= ~SPRITE_HIDDEN;
        } else {
            sprite->flags |= SPRITE_HIDDEN;
        }
        pickup->scene.active = 0;
        return;
    }

    case PICKUP_SET_FRAMES:
    {
        s32 denomination;

        sprite->frame_entry = bouncing_pickup_frames;
        sprite->source = bouncing_pickup_frames[0].source;
        sprite->frame_index = 0;
        sprite->frame_ticks = rand() & 3;
        sprite->flags &= ~SPRITE_HIDDEN;
        denomination = pickup->x;
        if (denomination == 0) {
            sprite->clut += 5;
        } else if (denomination == 1) {
            sprite->clut -= 5;
        }
        pickup->scene.active = 0;
        pickup->kind = PICKUP_FALL;
    }

    /* fallthrough */
    case PICKUP_FALL:
        advance_sprite_animation_and_textures(sprite);
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v += WORLD_UNITS(3);
        timer = --pickup->timer;
        if (timer > 0) {
            return;
        }
        SD_Call(0x501);
        motion->z.v = WORLD_UNITS(-64);
        motion->velocity_z.v = ((rand() & 0xFF) << 11) + (-0x180000);
        pickup->timer = (rand() & 0xF) + 30;
        pickup->kind = PICKUP_BOUNCE;
        return;

    case PICKUP_BOUNCE:
    {
        s32 floor_z = -0x400000;
        s32 idle_frame;

        advance_sprite_animation_and_textures(sprite);
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v += WORLD_UNITS(3);
        if (floor_z < motion->z.v) {
            SD_Call(0x501);
            motion->z.v = floor_z;
            motion->velocity_z.v = -motion->velocity_z.v >> 1;
        }
        if (offset_boxes_overlap(minigame_source_bounds, motion, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(AUDIO_COINS);
            reward = reward_units[pickup->x] * 100;
            GAME_STATE->town_money += reward;
            pickup_reward_total[0] += reward;
            pickup->kind = PICKUP_RETIRE;
        }
        timer = --pickup->timer;
        if (timer > 0) {
            return;
        }
        pickup->timer = 180;
        pickup->kind = PICKUP_REST;
        idle_frame = minigame_pickup_sprite_sources[pickup->x];
        sprite->clut = 0;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->source = idle_frame;
        motion->z.v = floor_z;
        return;
    }

    case PICKUP_REST:
        if (offset_boxes_overlap(minigame_source_bounds, motion, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(AUDIO_COINS);
            reward = reward_units[pickup->x] * 100;
            GAME_STATE->town_money += reward;
            pickup_reward_total[0] += reward;
            pickup->kind = PICKUP_RETIRE;
        }
        timer = --pickup->timer;
        if (timer > 0) {
            return;
        }
        pickup->timer = 31;
        pickup->kind = PICKUP_BLINK;
        return;

    case PICKUP_BLINK:
        if ((pickup->timer >> 2) & 1) {
            sprite->flags |= SPRITE_HIDDEN;
        } else {
            sprite->flags &= ~SPRITE_HIDDEN;
        }
        if (offset_boxes_overlap(minigame_source_bounds, motion, &view_reference_bounds, &view_reference_entity) != 0) {
            SD_Call(AUDIO_COINS);
            reward = reward_units[pickup->x] * 100;
            GAME_STATE->town_money += reward;
            pickup_reward_total[0] += reward;
            pickup->kind = PICKUP_RETIRE;
        }
        timer = --pickup->timer;
        if (timer > 0) {
            return;
        }
        pickup->kind = PICKUP_RETIRE;
        return;

    case PICKUP_RETIRE:
        unlink_scene_list_node(&pickup->scene);
        ((NODE_HEADER(pickup))->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;

        return;
    }
}
