#include "common.h"
#include "town/minigame.h"
#include "town/scene/collection.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/animation/score_motion_data.h"

#include "town/scene/animation.h"

#include "town/scene/value_total_data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

enum { SLOT_PLACE_COUNT = 3 };

/* Per-frame step for a coin of the older slot machine: it falls, bounces, lies, blinks and goes. From its settling
 * bounces on, a touch of the player adds its value times 1000 to the total. */
void old_slots_update_payout_object(SlotPayoutBody *pickup, ObjectPosition *motion, SpriteFrameState *part) {
    s32 reward_units[SLOT_PLACE_COUNT] = { 1, 10, 100 };
    SpritePartCommand *sprite_source;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    pickup->machine->win_flags |= SLOTS_COIN_ALIVE;

    switch (pickup->state) {
    case SLOT_COIN_FALLS:
        old_minigame_advance_sprite_animation_and_textures(part);
        motion->velocity_z.v += WORLD_UNITS(4);
        pickup->scene.active = 0;
        if (motion->z.v < 0) {
            return;
        }
        motion->z.v = 0;
        pickup->timer = 15;
        motion->velocity_x.v = ((old_minigame_rand() % 448) - 128) << 12;
        motion->velocity_y.v = ((old_minigame_rand() % 160) + 64) << 12;
        motion->velocity_z.v = WORLD_UNITS(-16);
        pickup->state++;
        return;
    case SLOT_COIN_BOUNCES_AWAY:
        old_minigame_advance_sprite_animation_and_textures(part);
        motion->velocity_z.v += WORLD_UNITS(4);
        pickup->timer--;
        if (motion->z.v < 0) {
            return;
        }
        if (pickup->timer > 0) {
            motion->z.v = 0;
            motion->velocity_z.v = -motion->velocity_z.v;
            return;
        }
        motion->z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        motion->velocity_z.v = ((old_minigame_rand() & 0xFF) << 11) - 0x150000;
        pickup->timer = (old_minigame_rand() & 0xF) + 30;
        pickup->state++;
        return;
    case SLOT_COIN_SETTLES:
        old_minigame_advance_sprite_animation_and_textures(part);
        motion->velocity_z.v += WORLD_UNITS(3);
        pickup->timer--;
        if (motion->z.v >= 0) {
            motion->z.v = 0;
            if (pickup->timer < 0) {
                sprite_source = falling_object_settled_sprite_sources[pickup->place];
                part->clut = 0;
                part->frame_index = 0;
                part->frame_ticks = 0;
                part->source = sprite_source;
                motion->velocity_z.v = 0;
                pickup->timer = 150;
                pickup->state++;
            } else {
                motion->velocity_z.v = -motion->velocity_z.v >> 1;
            }
        }
        if (old_minigame_offset_boxes_overlap(&falling_object_bounds, motion, &devkit_view_reference_bounds, &town_motion_state) != 0) {
            scene_value_total += reward_units[pickup->place] * OLD_SLOTS_UNIT;
            /* BYTES: stored through a plain pointer; through the member the compiler moves the store ahead of the scene total. */
            {
                s16 *state_word = &pickup->state;
                *state_word = SLOT_COIN_GONE;
            }
        }
        return;
    case SLOT_COIN_LIES:
        if (--pickup->timer < 0) {
            pickup->timer = 31;
            pickup->state++;
        }
        if (old_minigame_offset_boxes_overlap(&falling_object_bounds, motion, &devkit_view_reference_bounds, &town_motion_state) != 0) {
            scene_value_total += reward_units[pickup->place] * OLD_SLOTS_UNIT;
            /* BYTES: stored through a plain pointer; through the member the compiler moves the store ahead of the scene total. */
            {
                s16 *state_word = &pickup->state;
                *state_word = SLOT_COIN_GONE;
            }
        }
        return;
    case SLOT_COIN_BLINKS:
        if (old_minigame_offset_boxes_overlap(&falling_object_bounds, motion, &devkit_view_reference_bounds, &town_motion_state) != 0) {
            scene_value_total += reward_units[pickup->place] * OLD_SLOTS_UNIT;
            /* BYTES: stored through a plain pointer; through the member the compiler moves the store ahead of the scene total. */
            {
                s16 *state_word = &pickup->state;
                *state_word = SLOT_COIN_GONE;
            }
        }
        if ((pickup->timer >> 2) & 1) {
            part->flags |= SPRITE_HIDDEN;
        } else {
            part->flags &= ~SPRITE_HIDDEN;
        }
        if (--pickup->timer > 0) {
            return;
        }
        pickup->state = SLOT_COIN_GONE;
        return;
    case SLOT_COIN_GONE:
        old_minigame_unlink_scene_list_node(&pickup->scene);
        {
            u16 *flags = &NODE_HEADER(pickup)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}
