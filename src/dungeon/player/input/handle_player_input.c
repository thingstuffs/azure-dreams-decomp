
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
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/position.h"
#include "dungeon/player/state.h"
#include "dungeon/data.h"




#include "dungeon/player/input.h"
#include "dungeon/player/menu_action_data.h"
#include "slus.h"
#include "dungeon/player/object.h"

#include "dungeon/player/object/action_state.h"
#include "engine/graphics.h"
#include "engine/resource.h"
extern void (*actor_command_handlers[])(void);
extern u8 active_actor_command_code;
#include "dungeon/player/button_latch_data.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"

/* Handles actor commands, movement, and facing updates. */
void handle_player_input(PlayerRecord *player, ObjectPosition *motion, register SpriteFrameState *sprite, ActorRecord *actor) {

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
    u16 action_flags;
    u16 move_flags;
    u16 button_flags;
    u16 turn_flags;
    s32 next_angle;
    s32 input_flags;
    DungeonItemEntry *selected_target;
    u8 mode_cmd;
    u8 spell_cmd;
    u8 order_cmd;
    u8 item_cmd;
    u8 action_state;
    ActionLogEntry *command;
    DungeonItemEntry *target;
    PlayerRecord *action_actor;
    PlayerRecord *call_actor;
    ObjectPosition *call_motion;
    SpriteFrameState *call_sprite;
    u32 button_bits;
    GameWork *input;
    ActorRecord *player_actor = &player->actor;
    u8 target_cmd;
    s32 target_slot_addr;
    s32 action_kind;

    input = &g_game_work;
    action_state = player->actor.action_id;
    if (action_state != ACTOR_STATE_NO_OP) {
        if (action_state != PLAYER_STATE_IDLE_POSE) {
            if (player->actor.action_work.player.input_flags & 0x100) {
                begin_wake_nearby_monsters(&player->actor, motion, sprite, actor);
                return;
            }
            player->actor.action_id = ACTOR_STATE_NO_OP;
            player->actor.action_work.player.input_flags &= 0xFEFF;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            player_actor->action_phase = 0;
            player->actor.action_data.halves.low = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        }
        player->actor.action_timer = 0;
        select_position_data_and_update_owner(sprite, actor);
    }
    g_dungeon_status.flags &= 0xFF7F;
    status_count = actor->hp_delta;
    if ((status_count < 0) || (player->damage_reaction_flags & 1)) {
        begin_player_damage_reaction(&player->actor, motion, sprite, actor);
        return;
    }
    if (status_count > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, actor);
    }
    if (actor->flags14 & ACTOR_ATTACK_DODGED) {
        begin_actor_turn_toward_target(player, motion, sprite, actor);
        return;
    }
    if (!(player->actor.action_work.player.input_flags & 0x10)) {
        select_player_motion_animation(&player->actor, motion, sprite, actor);
        return;
    }
    if (actor->flags1C & ACTOR_ASLEEP) {
        begin_player_sleep_action(&player->actor, motion, sprite, actor);
        return;
    }
    if ((can_entity_gain_level(actor) == 0) || (begin_selected_target_level_up(&player->actor, motion, sprite, actor) == 0)) {
        action_flags = player->actor.action_work.player.input_flags;
        if (action_flags & 0x80) {
            begin_player_pickup_animation(player, motion, sprite, actor);
            return;
        }
        switch (g_dungeon_status.flags & 4) {
        case 0:
            if (actor->flags1C & ACTOR_PARALYZED) {
                if (!(GAME_STATE->log.head.flags & 1) && (((u32)input->buttons) & PAD_SQUARE)) {
                    actor->action_param = 2;
                    dungeon_menu_action_state.argument = 2;
                    begin_player_menu_action(&player->actor, motion, sprite, &D_8004F5F4);
                    selected_item_record_alias.item = NULL;
                    {

                        player->wait_object = 0;
                        player->selected_familiar = NULL;
                    }
                    return;
                }
                begin_player_wait_turn(&player->actor, motion, sprite, actor);
                return;
            }
            input_flags = GAME_STATE->log.head.flags;
            if (input_flags & 1) {
                player->actor.action_work.player.input_flags = action_flags & 0xFFFE;
                if (action_flags & 0x200) {
                    player->actor.action_work.player.input_flags = action_flags & 0xFDFE;
                    command = advance_monster_timed_sequence();
                    if (command == NULL) {
                        return;
                    }
                    normalized = command->action & 7;
                    old_angle = actor->facing;
                } else {
                    command = advance_monster_timed_sequence();
                    if (command == NULL) {
                        return;
                    }
                    normalized = command->action & 7;
                    old_angle = actor->facing;
                }
                normalized &= 0xFF;
                target_angle = normalized << 9;
                angle_bits = old_angle & 0xFFF;
                requested_angle = ((u32)normalized << 10) >> 1;
                actor->facing = angle_bits;
                if (angle_bits != requested_angle) {
                    normalized = old_angle & 0x800;
                    if (!normalized) {
                        normalized = old_angle & 0x7FF;
                    } else {
                        normalized = angle_bits | 0xF800;
                    }
                    actor->facing = normalized;
                    normalized = target_angle & 0x800;
                    if (!normalized) {
                        normalized = target_angle & 0x7FF;
                    } else {
                        normalized = target_angle | 0xF800;
                    }
                    target_angle = normalized;
                    angle_raw = target_angle << 16;
                    signed_target = (s32)angle_raw >> 16;
                    angle_or_flags = actor->facing;
                    angle_raw = ((u16)actor->facing);
                    angle_delta = angle_or_flags - signed_target;
                    if (angle_delta < 0) {
                        angle_delta = 0 - angle_delta;
                    }
                    if (angle_delta >= 0x801) {
                        actor->facing = ((target_angle & ~0xFFF) | (angle_raw & 0xFFF));
                    }
                    angle_or_flags = actor->facing;
                    angle_raw = ((u16)actor->facing);
                    next_angle = signed_target < angle_or_flags;
                    if (!next_angle) {
                        next_angle = angle_raw + 0x200;
                    } else {
                        next_angle = angle_raw - 0x200;
                    }
                    actor->facing = next_angle;
                    read_monster_script_entry();
                } else {
                    active_actor_command_code = (u8) (command->action & 0xF8);
                    switch (active_actor_command_code) {
                    default:
                        return;
                    case 0x08:
                    case 0xE0:
                    case 0xE8:
                    case 0xF0:
                    case 0xF8:
                        action_actor = player;
                        try_move_player(action_actor, motion, sprite, actor);
                        return;
                    case 0x10:
                        begin_player_wait_turn(&player->actor, motion, sprite, actor);
                        return;
                    case 0x18:
                        begin_front_tile_attack(player, motion, sprite, actor);
                        return;
                    case 0x20:
                        try_begin_lift_object(player, motion, sprite, actor);
                        return;
                    case 0x30:
                        begin_player_jump(&player->actor, motion, sprite, actor);
                        return;
                    case 0x48:
                        if ((s16) dispatch_selected_item_use(player, command->payload & 0x1F,
                            command[1].payload & 0x1F) < 0) {
                            read_monster_script_entry();
                            return;
                        }
                        initialize_monster_script_counter();
                        return;
                    case 0x50:
                        target_cmd = command->payload;
                        target_slot_addr = target_cmd & 0x60;
                        command = (void *) ((u32) target_slot_addr >> 5);

                        action_kind = 0x15;

                        if (dispatch_dungeon_category_action(player->actor.tail.player.familiars[(s32)command],
                            select_item_record_pointer(target_cmd & 0x1F), action_kind, 0) >= 0) {
                            return;
                        }
                        read_monster_script_entry();
                        return;
                    case 0x58:
                        begin_holding_item(&player->actor, motion, sprite, select_item_record_pointer(command->payload & 0x1F));
                        return;
                    case 0x68:
                        selected_target = select_item_record_pointer(command->payload & 0x1F);
                        call_actor = player;
                        call_motion = motion;
                        call_sprite = sprite;
                        angle_bits = (s32)(command->payload);
                        target = selected_target;
                        angle_bits = (s32)(((u32)angle_bits) & (0x60));
                        angle_bits = (s32)(((u32)angle_bits) >> (5));
                        request_familiar_deployment_change(call_actor, call_motion, call_sprite, target, (u32)angle_bits);
                        return;
                    case 0x88:
                        call_actor = player;
                        angle_bits = command->payload;
                        angle_bits &= 0x60;
                        angle_bits = (u32)angle_bits >> 5;
                        call_motion = motion;
                        target = call_actor->familiar_items[angle_bits];
                        call_sprite = sprite;
                        request_familiar_deployment_change(call_actor, call_motion, call_sprite, target, (u32)angle_bits);
                        return;
                    case 0x70:
                        mode_cmd = command->payload;
                        set_linked_actor_octant_facing((u32) (mode_cmd & 0x60) >> 5, mode_cmd & 7);
                        return;
                    case 0x78:
                        item_cmd = command->payload;
                        set_linked_actor_code_and_mirror((u32) (item_cmd & 0x60) >> 5, item_cmd & 0x1F);
                        return;
                    case 0x80:
                        spell_cmd = command->payload;
                        set_linked_actor_pending_value((u32) (spell_cmd & 0x60) >> 5, spell_cmd & 0x1F);
                        return;
                    case 0x90:
                        order_cmd = command->payload;
                        set_familiar_formation_offset((u32) (order_cmd & 0x60) >> 5, order_cmd & 7);
                        return;
                    case 0x98:
                        target = select_item_record_pointer(command->payload & 0x1F, old_angle);
                        if (target->flags & 0x20) {
                            resolve_familiar_deployment_request(&player->actor, motion, sprite, target);
                        } else {
                            begin_familiar_summoning(player, motion, sprite, target);
                        }
                        return;
                    case 0xA0:
                        begin_targeted_player_action(&player->actor, motion, sprite, actor);
                        return;
                    case 0xC8:
                        player->actor.action_timer =
                            command->payload & 0x7F;
                        begin_parameterized_actor_action(&player->actor, motion, sprite, player_facing_camera_direction_frames, 2);
                        return;
                    case 0xD8:
                        actor_command_handlers[command->payload & 0x7F]();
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
                    if (has_action_input_without_modifier() != 0) {
                        player->actor.action_data.halves.low = 0;
                    }
                    if ((player->actor.action_work.player.input_flags & 0x200) && (has_pending_actor_or_turn_action(actor) == 0)
                        && !(g_dungeon_status.flags & 4)) {
                        player->actor.action_work.player.input_flags &= 0xFDFF;
                        if (lookup_definition_pair_value(sprite->tile_x, sprite->tile_y)
                            != 0) {
                            begin_player_menu_action(&player->actor, motion, sprite, &player_menu_action_data);
                            return;
                        }
                    }
                    if (((u32)input->buttons) & PAD_SQUARE) {
                        begin_player_menu_action(&player->actor, motion, sprite, &submit_enabled_saved_display_value);
                        return;
                    }
                    if ((((u32)input->buttons) & PAD_TRIANGLE) || !(((u32)input->buttons) & (PAD_L2 | PAD_R2))
                        || (begin_familiar_command_selection(player, motion, sprite, (((u32) ((u32)input->buttons) >> 1) ^ 1) & 1, 0)
                        == 0)) {
                        input_angle = resolve_player_input_facing(player->actor.action_count, &player->actor.action_work.player.input_flags,
                            &actor->facing);
                        if (input_angle != 0xFFF) {
                            actor->facing = input_angle;
                            if (!(((u32)input->buttons) & PAD_TRIANGLE)) {
                                move_flags = player->actor.action_work.player.input_flags;
                                if (!(move_flags & 0x400)) {
                                    player->actor.action_work.player.input_flags = move_flags & 0xFFFE;
                                    if (actor->flags1C & ACTOR_CONFUSED) {
                                        actor->facing =
                                            (actor->facing + (generate_random_value() & 0xE00));
                                    }
                                    try_move_player(player, motion, sprite, actor);
                                    if (player->actor.action_id != ACTOR_STATE_NO_OP) {
                                        return;
                                    }
                                } else {
                                    player->actor.action_timer = 0;
                                }
                            } else {
                                player->actor.action_timer = 0;
                            }
                        }
                        button_bits = ((u32)input->buttons);
                        if ((button_bits & (PAD_TRIANGLE | PAD_CIRCLE)) == 0x30) {
                            player->actor.action_work.player.input_flags &= 0xFFFE;
                            begin_player_wait_turn(&player->actor, motion, sprite, actor);
                            return;
                        }
                        button_flags = player->actor.action_work.player.input_flags;
                        angle_or_flags = button_flags & 0x40;
                        if (angle_or_flags != 0) {
                            angle_or_flags = button_bits & PAD_CROSS;
                            if (angle_or_flags == 0) {
                                player->actor.action_work.player.input_flags = button_flags & 0xFFBF;
                            }
                        } else {
                            angle_or_flags = button_bits & PAD_CROSS;
                            if (angle_or_flags != 0) {
                                player->actor.action_work.player.input_flags = button_flags & 0xFFFE;
                                if (!(((u32)input->buttons) & PAD_CIRCLE)) {
                                    if ((s16)begin_front_tile_attack(player, motion, sprite, actor) != 0) {
                                        break;
                                    }
                                    return;
                                }
                                if (try_begin_lift_object(player, motion, sprite, actor) != 0) {
                                    return;
                                }
                            }
                        }
                        if (GAME_STATE->log.head.flags & 9) {
                            player->actor.action_data.halves.low = 0;
                        }
                        if (player->actor.action_id == ACTOR_STATE_NO_OP) {
                            player->actor.action_data.halves.low++;
                            if ((s16) player->actor.action_data.halves.low >= 0x3D) {
                                player->actor.action_data.halves.low = 0x3C;
                                enter_idle_timeout_pose(&player->actor, motion, sprite, actor);
                                return;
                            }
                        }
                    } else {
                        return;
                    }
                }
            }
        /* fallthrough */
        default:
            turn_flags = player->actor.action_work.player.input_flags;
            if (turn_flags & 1) {
                player->actor.action_work.player.input_flags = turn_flags & 0xFFFE;
                sprite->frameTable = player_landing_frame_set;
                set_sprite_animation_frame(sprite, player_landing_frame_set[VIEW_DIRECTION(actor->facing)], 0, 1);
            }
        }
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = player_wait_frames;
            set_sprite_animation_frame(sprite, player_wait_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
        }
    }
}
