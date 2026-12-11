
#include "common.h"
#include "shared/game_state.h"
#include "dungeon/system/random.h"
#include "engine/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/position.h"
#include "dungeon/player/state.h"
#include "dungeon/data.h"


typedef struct S_8008ACDC_6 {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
} S_8008ACDC_6;

typedef struct S_8008ACDC_7 {
    u8 pad_00[0xAC];
    s32 unk_AC;
} S_8008ACDC_7;   /* (void *) case50_bits in handle_player_input */

   /* (void *) case88_index in handle_player_input */

typedef struct S_8008ACDC_9 {
    u8 pad_00[0x3];
    u8 unk_03;
} S_8008ACDC_9;

s32 request_familiar_deployment_change(void *actor_arg, ObjectPosition *position, SpriteFrameState *display, DungeonItemEntry *item, s32 slot); /* extern */
#include "dungeon/player/input.h"
#include "dungeon/player/menu_action_data.h"
#include "slus.h"
#include "dungeon/player/object.h"

#include "dungeon/player/object/action_state.h"
#include "engine/graphics.h"
#include "engine/resource.h"
extern void (*actor_command_handlers[])(void);
extern u8 active_actor_command_code;
extern u8 dungeon_button_latch;
extern s32 menu_action_argument;

/* Handles actor commands, movement, and facing updates. */
void handle_player_input(ActorRecord *actor, ObjectPosition *motion, register SpriteFrameState *sprite, ActorRecord *stats) {

    s16 input_angle;
    s16 status_count;
    s32 target_angle;
    s32 requested_angle;
    s32 normalized;
    s32 angle_bits;
    s32 signed_target;
    s32 angle_or_flags;
    u32 angle_raw;
    s32 angle_delta;
    u16 old_angle;
    u16 idle_ticks;
    u16 action_flags;
    u16 move_flags;
    u16 button_flags;
    u16 turn_flags;
    s32 next_angle;
    s32 input_flags;
    s32 slot_addr;
    DungeonItemEntry *selected_target;
    u8 mode_cmd;
    u8 spell_cmd;
    u8 order_cmd;
    u8 item_cmd;
    u8 action_state;
    S_8008ACDC_6 *command;
    DungeonItemEntry *target;
    void *action_actor;
    ActorRecord *call_actor;
    ObjectPosition *call_motion;
    SpriteFrameState *call_sprite;
    u32 button_bits;
    GameWork *input;
    ActorRecord *player_actor = actor;
    ObjectPosition *position = motion;

    input = &g_game_work;
    action_state = actor->action_id;
    if (action_state != 0xE) {
        if (action_state != 0x17) {
            if (actor->unk_A0.parts.high & 0x100) {
                begin_wake_nearby_monsters(actor, motion, sprite, stats);
                return;
            }
            actor->action_id = 0xEU;
            actor->unk_A0.parts.high = actor->unk_A0.parts.high & 0xFEFF;
            sprite->flags = (u16) (sprite->flags & 0xF7FF);
            player_actor->action_phase = 0;
            actor->unk_A4.halves.low = 0U;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        }
        actor->action_timer = 0;
        select_position_data_and_update_owner(sprite, stats);
    }
    g_dungeon_status.flags = (u16) (g_dungeon_status.flags & 0xFF7F);
    status_count = stats->hp_delta;
    if ((status_count < 0) || (((PlayerRecord *)actor)->damage_reaction_flags & 1)) {
        begin_player_damage_reaction(actor, motion, sprite, stats);
        return;
    }
    if (status_count > 0) {
        apply_pending_byte_increase(actor, motion, sprite, stats);
    }
    if (stats->flags14 & 0x20000) {
        begin_actor_turn_toward_target((PlayerRecord *)actor, motion, sprite, stats);
        return;
    }
    if (!(actor->unk_A0.parts.high & 0x10)) {
        select_player_motion_animation(actor, motion, sprite, stats);
        return;
    }
    if (stats->flags1C & 0x200) {
        begin_player_sleep_action(actor, motion, sprite, stats);
        return;
    }
    if (((can_entity_gain_level(stats) << 0x10) == 0) || (begin_selected_target_level_up(actor, motion, sprite, stats) == 0)) {
        action_flags = actor->unk_A0.parts.high;
        if (action_flags & 0x80) {
            begin_player_pickup_animation(actor, motion, sprite, stats);
            return;
        }
        switch (g_dungeon_status.flags & 4) {
        case 0:
            if (stats->flags1C & 0x20) {
                if (!((GAME_STATE->log.head.flags) & 1) && (((u32)input->buttons) & 0x80)) {
                    stats->unk_8A = 2;
                    menu_action_argument = 2;
                    begin_player_menu_action(actor, motion, sprite, &D_8004F5F4);
                    selected_item_record_alias.item = NULL;
                    ((PlayerRecord *)actor)->wait_object = 0;
                    ((PlayerRecord *)actor)->selected_familiar = NULL;
                    return;
                }
                begin_player_wait_turn(actor, motion, sprite, stats);
                return;
            }
            input_flags = GAME_STATE->log.head.flags;
            if (input_flags & 1) {
                actor->unk_A0.parts.high = action_flags & 0xFFFE;
                if (action_flags & 0x200) {
                    actor->unk_A0.parts.high = action_flags & 0xFDFE;
                    command = advance_monster_timed_sequence();
                    if (command == NULL) {
                        return;
                    }
                    normalized = command->unk_01 & 7;
                    old_angle = (stats->facing);
                } else {
                    command = advance_monster_timed_sequence();
                    if (command == NULL) {
                        return;
                    }
                    normalized = command->unk_01 & 7;
                    old_angle = (stats->facing);
                }
                normalized &= 0xFF;
                target_angle = normalized << 9;
                angle_bits = old_angle & 0xFFF;
                requested_angle = ((u32)normalized << 10) >> 1;
                stats->facing = angle_bits;
                if (angle_bits != requested_angle) {
                    normalized = old_angle & 0x800;
                    if (!normalized) {
                        normalized = old_angle & 0x7FF;
                    } else {
                        normalized = angle_bits | 0xF800;
                    }
                    stats->facing = normalized;
                    normalized = target_angle & 0x800;
                    if (!normalized) {
                        normalized = target_angle & 0x7FF;
                    } else {
                        normalized = target_angle | 0xF800;
                    }
                    target_angle = normalized;
                    angle_raw = target_angle << 16;
                    signed_target = (s32)angle_raw >> 16;
                    angle_or_flags = stats->facing;
                    angle_raw = ((u16)stats->facing);
                    angle_delta = angle_or_flags - signed_target;
                    if (angle_delta < 0) {
                        angle_delta = 0 - angle_delta;
                    }
                    if (angle_delta >= 0x801) {
                        stats->facing = ((target_angle & ~0xFFF) | (angle_raw & 0xFFF));
                    }
                    angle_or_flags = stats->facing;
                    angle_raw = ((u16)stats->facing);
                    next_angle = signed_target < angle_or_flags;
                    if (!next_angle) {
                        next_angle = angle_raw + 0x200;
                    } else {
                        next_angle = angle_raw - 0x200;
                    }
                    stats->facing = next_angle;
                    read_monster_script_entry();
                } else {
                    active_actor_command_code = (u8) (command->unk_01 & 0xF8);
                    switch (active_actor_command_code) {
                    default:
                        return;
                    case 0x08:
                    case 0xE0:
                    case 0xE8:
                    case 0xF0:
                    case 0xF8:
                        action_actor = actor;
                        try_move_player(action_actor, motion, sprite, stats);
                        return;
                    case 0x10:
                        begin_player_wait_turn(actor, motion, sprite, stats);
                        return;
                    case 0x18:
                        begin_front_tile_attack(actor, motion, sprite, stats);
                        return;
                    case 0x20:
                        try_begin_lift_object((PlayerRecord *)actor, motion, sprite, stats);
                        return;
                    case 0x30:
                        begin_player_jump(actor, motion, sprite, stats);
                        return;
                    case 0x48:
                        if ((s16) dispatch_selected_item_use((PlayerRecord *)actor, command->unk_00 & 0x1F,
                            command->unk_02 & 0x1F) < 0) {
                            read_monster_script_entry();
                            return;
                        }
                        initialize_monster_script_counter();
                        return;
                    case 0x50:
                    {
                        u8 target_cmd;
                        s32 target_slot_addr;
                        s32 action_kind;
                        void *slot_target;

                        target_cmd = command->unk_00;
                        target_slot_addr = target_cmd & 0x60;
                        command = (void *) ((u32) target_slot_addr >> 5);

                        action_kind = 0x15;

                        if (dispatch_dungeon_category_action(((S_8008ACDC_7 *)((((s32)command << 2) + (long)actor)))->unk_AC,
                            select_item_record_pointer(target_cmd & 0x1F), action_kind, 0) >= 0) {
                            return;
                        }
                    }
                        read_monster_script_entry();
                        return;
                    case 0x58:
                        begin_holding_item(actor, motion, sprite, select_item_record_pointer(command->unk_00 & 0x1F));
                        return;
                    case 0x68:
                        selected_target = select_item_record_pointer(command->unk_00 & 0x1F);
                        call_actor = actor;
                        call_motion = motion;
                        call_sprite = sprite;
                        angle_bits = (s32)(command->unk_00);
                        target = selected_target;
                        angle_bits = (s32)(((u32)angle_bits) & (0x60));
                        angle_bits = (s32)(((u32)angle_bits) >> (5));
                        request_familiar_deployment_change(call_actor, call_motion, call_sprite, target, (u32)angle_bits);
                        return;
                    case 0x88:
                        call_actor = actor;
                        angle_bits = command->unk_00;
                        angle_bits &= 0x60;
                        angle_bits = (u32)angle_bits >> 5;
                        call_motion = motion;
                        slot_addr = (u32)angle_bits << 2;
                        slot_addr = slot_addr + (s32) call_actor;
                        target = (DungeonItemEntry *) ((FamiliarItemSlotView *)((void *) slot_addr))->item_address;
                        call_sprite = sprite;
                        request_familiar_deployment_change(call_actor, call_motion, call_sprite, target, (u32)angle_bits);
                        return;
                    case 0x70:
                        mode_cmd = command->unk_00;
                        set_linked_actor_octant_facing((u32) (mode_cmd & 0x60) >> 5, mode_cmd & 7);
                        return;
                    case 0x78:
                        item_cmd = command->unk_00;
                        set_linked_actor_code_and_mirror((u32) (item_cmd & 0x60) >> 5, item_cmd & 0x1F);
                        return;
                    case 0x80:
                        spell_cmd = command->unk_00;
                        set_linked_actor_pending_value((u32) (spell_cmd & 0x60) >> 5, spell_cmd & 0x1F);
                        return;
                    case 0x90:
                        order_cmd = command->unk_00;
                        set_familiar_formation_offset((u32) (order_cmd & 0x60) >> 5, order_cmd & 7);
                        return;
                    case 0x98:
                        target = select_item_record_pointer(command->unk_00 & 0x1F, old_angle);
                        if (((S_8008ACDC_9 *)target)->unk_03 & 0x20) {
                            resolve_familiar_deployment_request(actor, motion, sprite, target);
                        } else {
                            begin_familiar_summoning(actor, motion, sprite, target);
                        }
                        return;
                    case 0xA0:
                        begin_targeted_player_action(actor, motion, sprite, stats);
                        return;
                    case 0xC8:
                        actor->action_timer =
                            command->unk_00 & 0x7F;
                        begin_parameterized_actor_action(actor, motion, sprite, player_facing_camera_direction_frames, 2);
                        return;
                    case 0xD8:
                        actor_command_handlers[command->unk_00 & 0x7F]();
                        return;
                    }
                }
            } else {
                active_actor_command_code = 0;
                if (input_flags & 4) {
                    if (dungeon_button_latch == 0) {
                        dungeon_button_latch = 1;
                        request_scene_dispatch_state(3);
                        return;
                    }
                    return;
                } else {
                    if ((has_action_input_without_modifier() << 0x10) != 0) {
                        actor->unk_A4.halves.low = 0U;
                    }
                    if ((actor->unk_A0.parts.high & 0x200) && ((has_pending_actor_or_turn_action(stats) << 0x10) == 0)
                        && !(g_dungeon_status.flags & 4)) {
                        actor->unk_A0.parts.high =
                            actor->unk_A0.parts.high & 0xFDFF;
                        if ((lookup_definition_pair_value(sprite->tile_x, sprite->tile_y) << 0x10)
                            != 0) {
                            begin_player_menu_action(actor, motion, sprite, &player_menu_action_data);
                            return;
                        }
                    }
                    if (((u32)input->buttons) & 0x80) {
                        begin_player_menu_action(actor, motion, sprite, &submit_enabled_saved_display_value);
                        return;
                    }
                    if ((((u32)input->buttons) & 0x10) || !(((u32)input->buttons) & 3)
                        || (begin_familiar_command_selection((PlayerRecord *)actor, motion, sprite, (((u32) ((u32)input->buttons) >> 1) ^ 1) & 1, 0)
                        == 0)) {
                        input_angle = resolve_player_input_facing((actor->unk_9E), (u16 *)&actor->unk_A0.parts.high,
                            (u16 *)&stats->facing);
                        if (input_angle != 0xFFF) {
                            stats->facing = input_angle;
                            if (!(((u32)input->buttons) & 0x10)) {
                                move_flags = actor->unk_A0.parts.high;
                                if (!(move_flags & 0x400)) {
                                    actor->unk_A0.parts.high = move_flags & 0xFFFE;
                                    if (stats->flags1C & 0x400) {
                                        stats->facing =
                                            ((stats->facing) + (generate_random_value() & 0xE00));
                                    }
                                    try_move_player(actor, motion, sprite, stats);
                                    if (actor->action_id != 0xE) {
                                        return;
                                    }
                                } else {
                                    actor->action_timer = 0;
                                }
                            } else {
                                actor->action_timer = 0;
                            }
                        }
                        button_bits = ((u32)input->buttons);
                        if ((button_bits & 0x30) == 0x30) {
                            actor->unk_A0.parts.high =
                                actor->unk_A0.parts.high & 0xFFFE;
                            begin_player_wait_turn(actor, motion, sprite, stats);
                            return;
                        }
                        button_flags = actor->unk_A0.parts.high;
                        angle_or_flags = button_flags & 0x40;
                        if (angle_or_flags != 0) {
                            angle_or_flags = button_bits & 0x40;
                            if (angle_or_flags == 0) {
                                actor->unk_A0.parts.high = button_flags & 0xFFBF;
                            }
                        } else {
                            angle_or_flags = button_bits & 0x40;
                            if (angle_or_flags != 0) {
                                actor->unk_A0.parts.high = button_flags & 0xFFFE;
                                if (!(((u32)input->buttons) & 0x20)) {
                                    if ((begin_front_tile_attack(actor, motion, sprite, stats) << 0x10) != 0) {
                                        break;
                                    }
                                    return;
                                }
                                if (try_begin_lift_object((PlayerRecord *)actor, motion, sprite, stats) != 0) {
                                    return;
                                }
                            }
                        }
                        if ((GAME_STATE->log.head.flags) & 9) {
                            actor->unk_A4.halves.low = 0U;
                        }
                        if (actor->action_id == 0xE) {
                            idle_ticks = actor->unk_A4.halves.low + 1;
                            actor->unk_A4.halves.low = idle_ticks;
                            if ((s16) idle_ticks >= 0x3D) {
                                actor->unk_A4.halves.low = 0x3CU;
                                enter_idle_timeout_pose(actor, motion, sprite, stats);
                                return;
                            }
                        }
                    } else {
                        return;
                    }
                }
            }
        default:
            turn_flags = actor->unk_A0.parts.high;
            if (turn_flags & 1) {
                actor->unk_A0.parts.high = turn_flags & 0xFFFE;
                sprite->frameTable = player_landing_frame_set;
                set_sprite_animation_frame(sprite, player_landing_frame_set[((s32) (g_game_work.view.camera_rotation.parts.viewAngle
                    + (stats->facing) + 0x100) >> 9) & 7], 0, 1);
            }
        }
        if (sprite->flags & 0xE000) {
            sprite->frameTable = player_wait_frames;
            set_sprite_animation_frame(sprite, player_wait_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle
                + (stats->facing) + 0x100) >> 9) & 7], 0, 1);
        }
    }
    return;
}
