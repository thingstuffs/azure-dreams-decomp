#include "shared/actor_status_flags.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "dungeon/monster/killer.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/status.h"
#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"



#include "dungeon/actor/spend_actor_mp_api.h"

#include "shared/dungeon_floor.h"
#include "shared/actor_action_flags.h"

/* Displays a directional message, animates a rising attack, applies damage, spends MP, and restores actor
 * state. */
void advance_killer_jump_attack(ActorRecord *action_record, ObjectPosition *motion_data, SpriteFrameState *status_record, ActorRecord *entity_data)
{
    s32 state;
    void *saved;
    s32 value;
    s32 index;
    u16 timer;

    state = action_record->action_phase;
    switch (state) {
    case 0:
        saved = get_unused_text_buffer();
        if ((((u16)entity_data->facing) >> 9) & 1) {
            clear_byte_and_advance(expand_text_control_codes(
                dungeon_killer_psyched_up_tail_message, append_entity_display_text(entity_data, saved)));
        } else {
            clear_byte_and_advance(expand_text_control_codes(
                dungeon_killer_true_power_tail_message, append_entity_display_text(entity_data, saved)));
        }
        display_text_with_fullwidth_adjustment(saved);

        if (status_record->flags & SPRITE_OFFSCREEN) {
            action_record->action_phase = 3;
            action_record->action_timer = 0;
            status_record->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(entity_data, status_record, entity_data->facing, 1);
            break;
        }
        status_record->frameTable = killer_jump_attack_leap_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->facing + 0x100) >> 9;
        select_sprite_entry(status_record, killer_jump_attack_leap_direction_frames[index & 7], 0);
        action_record->height_offset.value = 0;
        action_record->action_state_flags |= 8;
        motion_data->velocity_z.v = 0xFFF00000;
        action_record->action_phase++;
        break;
    case 1:
        value = motion_data->velocity_z.v + 0x20000;
        motion_data->velocity_z.v = value;
        action_record->height_offset.value += value;
        if (!(status_record->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }
        status_record->frameTable = killer_jump_attack_strike_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->facing + 0x100) >> 9;
        select_sprite_entry(status_record, killer_jump_attack_strike_direction_frames[index & 7], 0);
        action_record->action_timer = 8;
        action_record->action_state_flags &= 0xFFF7;
        action_record->action_phase++;
        break;
    case 2:
        timer = action_record->action_timer - 1;
        action_record->action_timer = timer;
        if (((timer << 16) == 0) || (status_record->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(entity_data, status_record, entity_data->facing, 1);
        }
        if (!(status_record->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }
        status_record->frameTable = killer_jump_attack_recover_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->facing + 0x100) >> 9;
        select_sprite_entry(status_record, killer_jump_attack_recover_direction_frames[index & 7], 0);

        action_record->action_phase++;
        break;
    case 3:
        if (status_record->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            motion_data->velocity_y.v = 0;
            motion_data->velocity_x.v = 0;
            spend_actor_mp(entity_data, 0x1000);
            action_record->unk_8C.handler = killer_action_resume_address;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(entity_data);

            if (action_record->action_state_flags & 0x4000) {
                entity_data->flags1C |= ACTOR_ANGRY;
            } else {
                entity_data->flags1C &= ~ACTOR_ANGRY;
            }
            entity_data->luck = action_record->tail.scratch.killer.saved_luck;
            if (entity_data->pending_turn_updates == 0) {
                entity_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            } else {
                actor_update_node_cursor = NODE_HEADER(entity_data);
            }
        }
        break;
    }
}
