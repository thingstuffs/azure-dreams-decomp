#include "shared/item_ids.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/troll.h"

#include "shared/gpu_packets.h"
#include "shared/entity.h"
#include "dungeon/data.h"

struct SpriteFrameState;

/* Updates the kind-specific display table and selects its direction entry. */
void select_kind_display_entry(ActorRecord *body, ObjectPosition *position, SpriteFrameState *display, ActorRecord *actor)
{
    u8 kind;
    s32 direction_index;

    kind = actor->carried_item.subtype;
    switch (kind) {
    case ITEM_TROLL_SWORD:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            if (display->frameTable != troll_slot_c_form_13_dormant_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_slot_c_form_13_dormant_direction_frames, actor->facing);
            }
        } else {
            if (display->frameTable != troll_slot_c_form_13_idle_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_slot_c_form_13_idle_direction_frames, actor->facing);
            }
        }
        break;
    case ITEM_HAMMER:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            if (display->frameTable != troll_slot_c_form_14_dormant_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_slot_c_form_14_dormant_direction_frames, actor->facing);
            }
        } else {
            if (display->frameTable != troll_slot_c_form_14_idle_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_slot_c_form_14_idle_direction_frames, actor->facing);
            }
        }
        break;
    case ITEM_BOW_GUN:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            if (display->frameTable != troll_slot_c_ranged_form_dormant_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_slot_c_ranged_form_dormant_direction_frames, actor->facing);
            }
        } else {
            if (display->frameTable != troll_slot_c_ranged_form_idle_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_slot_c_ranged_form_idle_direction_frames, actor->facing);
            }
        }
        break;
    default:
        break;
    }

    if (update_actor_transform_from_parent(body, position, display, actor) != 0) {
        if (check_actor_floor_trap(display, actor) > 0) {
            body->action_callback.handler = troll_slot_c_action_callback;
        }
        return;
    }

    switch (actor->carried_item.subtype) {
    case ITEM_TROLL_SWORD:
        if (display->frameTable != troll_slot_c_form_13_dormant_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_form_13_wake_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(display, troll_slot_c_form_13_wake_direction_frames[direction_index & DIRECTION_MASK], 0);
        return;
    case ITEM_HAMMER:
        if (display->frameTable != troll_slot_c_form_14_dormant_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_form_14_wake_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(display, troll_slot_c_form_14_wake_direction_frames[direction_index & DIRECTION_MASK], 0);
        return;
    case ITEM_BOW_GUN:
        if (display->frameTable != troll_slot_c_ranged_form_dormant_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_ranged_form_walk_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(display, troll_slot_c_ranged_form_walk_direction_frames[direction_index & DIRECTION_MASK], 0);
        return;
    default:
        return;
    }
}
