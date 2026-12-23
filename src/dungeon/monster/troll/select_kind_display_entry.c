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
    case TROLL_SWORD_THIRD:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            if (display->frameTable != troll_slot_c_form_13_dormant_direction_frames) {
                display->frameTable = troll_slot_c_form_13_dormant_direction_frames;
                select_sprite_entry(display, troll_slot_c_form_13_dormant_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            }
        } else {
            if (display->frameTable != troll_slot_c_form_13_idle_direction_frames) {
                display->frameTable = troll_slot_c_form_13_idle_direction_frames;
                select_sprite_entry(display, troll_slot_c_form_13_idle_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            }
        }
        break;
    case TROLL_SWORD_FIRST:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            if (display->frameTable != troll_slot_c_form_14_dormant_direction_frames) {
                display->frameTable = troll_slot_c_form_14_dormant_direction_frames;
                select_sprite_entry(display, troll_slot_c_form_14_dormant_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            }
        } else {
            if (display->frameTable != troll_slot_c_form_14_idle_direction_frames) {
                display->frameTable = troll_slot_c_form_14_idle_direction_frames;
                select_sprite_entry(display, troll_slot_c_form_14_idle_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            }
        }
        break;
    case TROLL_SWORD_SECOND:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            if (display->frameTable != troll_slot_c_ranged_form_dormant_direction_frames) {
                display->frameTable = troll_slot_c_ranged_form_dormant_direction_frames;
                select_sprite_entry(display, troll_slot_c_ranged_form_dormant_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            }
        } else {
            if (display->frameTable != troll_slot_c_ranged_form_idle_direction_frames) {
                display->frameTable = troll_slot_c_ranged_form_idle_direction_frames;
                select_sprite_entry(display, troll_slot_c_ranged_form_idle_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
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
    case TROLL_SWORD_THIRD:
        if (display->frameTable != troll_slot_c_form_13_dormant_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_form_13_wake_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_slot_c_form_13_wake_direction_frames[direction_index & 7], 0);
        return;
    case TROLL_SWORD_FIRST:
        if (display->frameTable != troll_slot_c_form_14_dormant_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_form_14_wake_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_slot_c_form_14_wake_direction_frames[direction_index & 7], 0);
        return;
    case TROLL_SWORD_SECOND:
        if (display->frameTable != troll_slot_c_ranged_form_dormant_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_ranged_form_walk_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_slot_c_ranged_form_walk_direction_frames[direction_index & 7], 0);
        return;
    default:
        return;
    }
}
