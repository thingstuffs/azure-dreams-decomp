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
void select_kind_display_entry(ActorRecord *owner, ObjectPosition *context, SpriteFrameState *display_arg, ActorRecord *state_arg)
{
    SpriteFrameState *display= display_arg;
    ActorRecord *state = state_arg;
    u8 *selected_table;
    u8 *current_table;
    u8 kind;
    s32 direction_index;

    kind = state->carried_item.subtype;
    switch (kind) {
    case 13:
        if ((state->flags1C & ACTOR_ASLEEP) != 0 || state->mp == 0) {
            current_table = display->frameTable;
            selected_table = troll_slot_c_form_13_dormant_direction_frames;
        } else {
            current_table = display->frameTable;
            selected_table = troll_slot_c_form_13_idle_direction_frames;
        }
        if (current_table != selected_table) {
            display->frameTable = selected_table;
            direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9;
            select_sprite_entry(display, selected_table[direction_index & 7], 0);
        }
        break;
    case 14:
        if ((state->flags1C & ACTOR_ASLEEP) != 0 || state->mp == 0) {
            current_table = display->frameTable;
            selected_table = troll_slot_c_form_14_dormant_direction_frames;
        } else {
            current_table = display->frameTable;
            selected_table = troll_slot_c_form_14_idle_direction_frames;
        }
        if (current_table != selected_table) {
            display->frameTable = selected_table;
            direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9;
            select_sprite_entry(display, selected_table[direction_index & 7], 0);
        }
        break;
    case 15:
        if ((state->flags1C & ACTOR_ASLEEP) != 0 || state->mp == 0) {
            current_table = display->frameTable;
            selected_table = troll_slot_c_ranged_form_dormant_direction_frames;
        } else {
            current_table = display->frameTable;
            selected_table = troll_slot_c_ranged_form_idle_direction_frames;
        }
        if (current_table != selected_table) {
            display->frameTable = selected_table;
            direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9;
            select_sprite_entry(display, *(u8 *)((direction_index & 7) + (unsigned long)selected_table), 0); /* BYTES: the integer sum keeps the addu operand order; table index spellings swap it (bytes-20261221-m19) */
        }
        break;
    default:
        break;
    }

    if (update_actor_transform_from_parent(owner, context, display, state) != 0) {
        if ((check_actor_floor_trap(display, state) << 16) > 0) {
            owner->unk_8C.handler = troll_slot_c_action_callback;
        }
        return;
    }

    switch (state->carried_item.subtype) {
    case 13:
        if (display->frameTable != troll_slot_c_form_13_dormant_direction_frames ||
            (state->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_form_13_wake_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_slot_c_form_13_wake_direction_frames[direction_index & 7], 0);
        return;
    case 14:
        if (display->frameTable != troll_slot_c_form_14_dormant_direction_frames ||
            (state->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_form_14_wake_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_slot_c_form_14_wake_direction_frames[direction_index & 7], 0);
        return;
    case 15:
        if (display->frameTable != troll_slot_c_ranged_form_dormant_direction_frames ||
            (state->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_slot_c_ranged_form_walk_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_slot_c_ranged_form_walk_direction_frames[direction_index & 7], 0);
        return;
    default:
        return;
    }
}
