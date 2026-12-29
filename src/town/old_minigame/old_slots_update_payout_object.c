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
void old_slots_update_payout_object(SlotPayoutBody *obj, ObjectPosition *motion, SpriteFrameState *part) {
    s32 reward_units[SLOT_PLACE_COUNT] = { 1, 10, 100 };
    SpritePartCommand *sprite_source;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    obj->machine->win_flags |= SLOTS_COIN_ALIVE;

    switch (obj->state) {
    case SLOT_COIN_FALLS:
        advance_sprite_animation_and_textures_8003EA54(part);
        motion->velocity_z.v += WORLD_UNITS(4);
        obj->scene.active = 0;
        if (motion->z.v < 0) {
            return;
        }
        motion->z.v = 0;
        obj->timer = 15;
        motion->velocity_x.v = ((rand_80071494() % 448) - 128) << 12;
        motion->velocity_y.v = ((rand_80071494() % 160) + 64) << 12;
        motion->velocity_z.v = WORLD_UNITS(-16);
        obj->state++;
        return;
    case SLOT_COIN_BOUNCES_AWAY:
        advance_sprite_animation_and_textures_8003EA54(part);
        motion->velocity_z.v += WORLD_UNITS(4);
        obj->timer--;
        if (motion->z.v < 0) {
            return;
        }
        if (obj->timer > 0) {
            motion->z.v = 0;
            motion->velocity_z.v = -motion->velocity_z.v;
            return;
        }
        motion->z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        motion->velocity_z.v = ((rand_80071494() & 0xFF) << 11) - 0x150000;
        obj->timer = (rand_80071494() & 0xF) + 30;
        obj->state++;
        return;
    case SLOT_COIN_SETTLES:
        advance_sprite_animation_and_textures_8003EA54(part);
        motion->velocity_z.v += WORLD_UNITS(3);
        obj->timer--;
        if (motion->z.v >= 0) {
            motion->z.v = 0;
            if (obj->timer < 0) {
                sprite_source = falling_object_settled_sprite_sources[obj->place];
                part->clut = 0;
                part->frame_index = 0;
                part->frame_ticks = 0;
                part->source = sprite_source;
                motion->velocity_z.v = 0;
                obj->timer = 150;
                obj->state++;
            } else {
                motion->velocity_z.v = -motion->velocity_z.v >> 1;
            }
        }
        if (offset_boxes_overlap_80240810(&falling_object_bounds, motion, &devkit_view_reference_bounds, &town_motion_state) != 0) {
            scene_value_total += reward_units[obj->place] * OLD_SLOTS_UNIT;
            /* BYTES: stored through a plain pointer; through the member the compiler moves the store ahead of the scene total. */
            {
                s16 *state_word = &obj->state;
                *state_word = SLOT_COIN_GONE;
            }
        }
        return;
    case SLOT_COIN_LIES:
        if (--obj->timer < 0) {
            obj->timer = 31;
            obj->state++;
        }
        if (offset_boxes_overlap_80240810(&falling_object_bounds, motion, &devkit_view_reference_bounds, &town_motion_state) != 0) {
            scene_value_total += reward_units[obj->place] * OLD_SLOTS_UNIT;
            /* BYTES: stored through a plain pointer; through the member the compiler moves the store ahead of the scene total. */
            {
                s16 *state_word = &obj->state;
                *state_word = SLOT_COIN_GONE;
            }
        }
        return;
    case SLOT_COIN_BLINKS:
        if (offset_boxes_overlap_80240810(&falling_object_bounds, motion, &devkit_view_reference_bounds, &town_motion_state) != 0) {
            scene_value_total += reward_units[obj->place] * OLD_SLOTS_UNIT;
            /* BYTES: stored through a plain pointer; through the member the compiler moves the store ahead of the scene total. */
            {
                s16 *state_word = &obj->state;
                *state_word = SLOT_COIN_GONE;
            }
        }
        if ((obj->timer >> 2) & 1) {
            part->flags |= SPRITE_HIDDEN;
        } else {
            part->flags &= ~SPRITE_HIDDEN;
        }
        if (--obj->timer > 0) {
            return;
        }
        obj->state = SLOT_COIN_GONE;
        return;
    case SLOT_COIN_GONE:
        unlink_scene_list_node_8023FB18(&obj->scene);
        {
            u16 *flags = &NODE_HEADER(obj)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}
