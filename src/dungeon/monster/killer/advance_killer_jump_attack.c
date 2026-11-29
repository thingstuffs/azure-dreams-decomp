#include "shared/actor_status_flags.h"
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


typedef struct S_80173C20_1 {
    u8 pad_00[0x3];
    u8 unk_03;
    u8 pad_04[0x18];
    u32 unk_1C;
    u8 pad_20[0xA];
    s16 unk_2A;
    u8 pad_2C[0x1A];
    u16 unk_46;
    u8 pad_48[0x25];
    s8 unk_6D;
} S_80173C20_1;   /* entity_data in advance_killer_jump_attack */

#include "dungeon/actor/spend_actor_mp_api.h"

extern u8 dungeon_killer_psyched_up_tail_message[];
extern u8 dungeon_killer_true_power_tail_message[];
extern u8 killer_action_resume_address;
extern u8 killer_jump_attack_leap_direction_frames[];
extern u8 killer_jump_attack_strike_direction_frames[];
extern u8 killer_jump_attack_recover_direction_frames[];

/* Displays a directional message, animates a rising attack, applies damage, spends MP, and restores actor
 * state. */
void advance_killer_jump_attack(ActorRecord *action_record, ObjectPosition *motion_data, SpriteFrameState *status_record, void *entity_data_arg)
{
    S_80173C20_1 *entity_data = entity_data_arg;
    s32 state;
    void *saved;
    s32 value;
    s32 index;
    u16 timer;

    state = action_record->action_phase;
    switch (state) {
    case 0:
        saved = get_unused_text_buffer();
        if ((((u16)entity_data->unk_2A) >> 9) & 1) {
            clear_byte_and_advance(expand_text_control_codes(
                dungeon_killer_psyched_up_tail_message, append_entity_display_text(entity_data, saved)));
        } else {
            clear_byte_and_advance(expand_text_control_codes(
                dungeon_killer_true_power_tail_message, append_entity_display_text(entity_data, saved)));
        }
        display_text_with_fullwidth_adjustment(saved);

        if (status_record->flags & 0x8000) {
            action_record->action_phase = 3;
            action_record->action_timer = 0;
            status_record->flags |= 0x6000;
            resolve_attack_damage_and_effects(entity_data, status_record, entity_data->unk_2A, 1);
            break;
        }
        status_record->frameTable = killer_jump_attack_leap_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->unk_2A + 0x100) >> 9;
        select_sprite_entry(status_record, killer_jump_attack_leap_direction_frames[index & 7], 0);
        action_record->unk_90.value = 0;
        action_record->action_state_flags |= 8;
        motion_data->velocity_z.v = 0xFFF00000;
        action_record->action_phase++;
        break;
    case 1:
        value = motion_data->velocity_z.v + 0x20000;
        motion_data->velocity_z.v = value;
        action_record->unk_90.value += value;
        if (!(status_record->flags & 0xE000)) {
            break;
        }
        status_record->frameTable = killer_jump_attack_strike_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->unk_2A + 0x100) >> 9;
        select_sprite_entry(status_record, killer_jump_attack_strike_direction_frames[index & 7], 0);
        action_record->action_timer = 8;
        action_record->action_state_flags &= 0xFFF7;
        action_record->action_phase++;
        break;
    case 2:
        timer = action_record->action_timer - 1;
        action_record->action_timer = timer;
        if (((timer << 16) == 0) || (status_record->flags & 0x8000)) {
            resolve_attack_damage_and_effects(entity_data, status_record, entity_data->unk_2A, 1);
        }
        if (!(status_record->flags & 0xE000)) {
            break;
        }
        status_record->frameTable = killer_jump_attack_recover_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->unk_2A + 0x100) >> 9;
        select_sprite_entry(status_record, killer_jump_attack_recover_direction_frames[index & 7], 0);

        action_record->action_phase++;
        break;
    case 3:
        if (status_record->flags & 0xE000) {
            motion_data->velocity_y.v = 0;
            motion_data->velocity_x.v = 0;
            spend_actor_mp(entity_data_arg, 0x1000);
            action_record->unk_8C.address = &killer_action_resume_address;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(entity_data);

            if (action_record->action_state_flags & 0x4000) {
                entity_data->unk_1C |= ACTOR_ANGRY;
            } else {
                entity_data->unk_1C &= ~ACTOR_ANGRY;
            }
            entity_data->unk_03 = action_record->unk_AC.byte;
            if (entity_data->unk_6D == 0) {
                entity_data->unk_46 &= 0x7FFF;
            } else {
                actor_update_node_cursor = NODE_HEADER(entity_data);
            }
        }
        break;
    }
}
