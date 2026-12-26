
#include "common.h"
#include "shared/dungeon_item_entries.h"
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
#include "dungeon/menu_cache_close.h"
#include "slus.h"
#include "dungeon/player/object.h"

#include "dungeon/player/object/action_state.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "dungeon/player/button_latch_data.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"

/* Handles actor commands, movement, and facing updates. */
void handle_player_input(PlayerRecord *player, ObjectPosition *motion, register SpriteFrameState *sprite, ActorRecord *actor) {

    s16 input_angle;
    s16 value; /* the pending HP change, then the familiar slot of a recorded command */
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
    s32 action_kind;

    input = &g_game_work;
    action_state = player->actor.action_id;
    if (action_state != ACTOR_STATE_NO_OP) {
        if (action_state != PLAYER_STATE_IDLE_POSE) {
            if (player->actor.action_work.player.input_flags & PLAYER_WAKE_DUE) {
                begin_wake_nearby_monsters(&player->actor, motion, sprite, actor);
                return;
            }
            player->actor.action_id = ACTOR_STATE_NO_OP;
            player->actor.action_work.player.input_flags &= ~PLAYER_WAKE_DUE;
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
    g_dungeon_status.flags &= ~TURN_FAST;
    value = actor->hp_delta;
    if ((value < 0) || (player->damage_reaction_flags & PLAYER_DAMAGE_REACTION_DUE)) {
        begin_player_damage_reaction(player, motion, sprite, actor);
        return;
    }
    if (value > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, actor);
    }
    if (actor->flags14 & ACTOR_ATTACK_DODGED) {
        begin_actor_turn_toward_target(player, motion, sprite, actor);
        return;
    }
    if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
        select_player_motion_animation(&player->actor, motion, sprite, actor);
        return;
    }
    if (actor->flags1C & ACTOR_ASLEEP) {
        begin_player_sleep_action(&player->actor, motion, sprite, actor);
        return;
    }
    if ((can_entity_gain_level(actor) == 0) || (begin_selected_target_level_up(&player->actor, motion, sprite, actor) == 0)) {
        action_flags = player->actor.action_work.player.input_flags;
        if (action_flags & PLAYER_PICKUP_DUE) {
            begin_player_pickup_animation(player, motion, sprite, actor);
            return;
        }
        switch (g_dungeon_status.flags & TURN_INPUT_HELD) {
        case 0:
            if (actor->flags1C & ACTOR_PARALYZED) {
                if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK) && (input->buttons & PAD_SQUARE)) {
                    actor->action_param = 2;
                    dungeon_menu_action_state.argument = 2;
                    begin_player_menu_action(&player->actor, motion, sprite, &create_animated_selection_menu_owner);
                    selected_item_record_alias.subject.item = NULL;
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
            if (input_flags & LOG_PLAYBACK) {
                player->actor.action_work.player.input_flags = action_flags & ~PLAYER_LANDING_DUE;
                if (action_flags & PLAYER_ON_MENU_TILE) {
                    player->actor.action_work.player.input_flags = action_flags & ~(PLAYER_LANDING_DUE | PLAYER_ON_MENU_TILE);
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
                angle_bits = old_angle & ANGLE_MASK;
                requested_angle = (normalized << 10) >> 1;
                actor->facing = angle_bits;
                if (angle_bits != requested_angle) {
                    normalized = old_angle & ANGLE_HALF_TURN;
                    if (!normalized) {
                        normalized = old_angle & 0x7FF;
                    } else {
                        normalized = angle_bits | 0xF800;
                    }
                    actor->facing = normalized;
                    normalized = target_angle & ANGLE_HALF_TURN;
                    if (!normalized) {
                        normalized = target_angle & 0x7FF;
                    } else {
                        normalized = target_angle | 0xF800;
                    }
                    target_angle = normalized;
                    angle_raw = target_angle << 16;
                    signed_target = (s32)angle_raw >> 16;
                    angle_or_flags = actor->facing;
                    angle_raw = (u16)actor->facing;
                    angle_delta = angle_or_flags - signed_target;
                    if (angle_delta < 0) {
                        angle_delta = 0 - angle_delta;
                    }
                    if (angle_delta > ANGLE_HALF_TURN) {
                        actor->facing = ((target_angle & ~ANGLE_MASK) | (angle_raw & ANGLE_MASK));
                    }
                    angle_or_flags = actor->facing;
                    angle_raw = (u16)actor->facing;
                    next_angle = signed_target < angle_or_flags;
                    if (!next_angle) {
                        next_angle = angle_raw + ANGLE_STEP;
                    } else {
                        next_angle = angle_raw - ANGLE_STEP;
                    }
                    actor->facing = next_angle;
                    read_monster_script_entry();
                } else {
                    active_actor_command_code = command->action & LOG_ACTION_CODE_MASK;
                    switch (active_actor_command_code) {
                    default:
                        return;
                    case LOG_ACTION_MOVE:
                    case 0xE0:
                    case 0xE8:
                    case 0xF0:
                    case 0xF8:
                        action_actor = player;
                        try_move_player(action_actor, motion, sprite, actor);
                        return;
                    case LOG_ACTION_WAIT:
                        begin_player_wait_turn(&player->actor, motion, sprite, actor);
                        return;
                    case LOG_ACTION_ATTACK:
                        begin_front_tile_attack(player, motion, sprite, actor);
                        return;
                    case LOG_ACTION_LIFT:
                        try_begin_lift_object(player, motion, sprite, actor);
                        return;
                    case LOG_ACTION_JUMP_OR_THROW:
                        begin_player_jump(&player->actor, motion, sprite, actor);
                        return;
                    case LOG_ACTION_USE_ITEM:
                        if (dispatch_selected_item_use(player, command->payload & LOG_VALUE_MASK,
                            command[1].payload & LOG_VALUE_MASK) < 0) {
                            read_monster_script_entry();
                            return;
                        }
                        initialize_monster_script_counter();
                        return;
                    case LOG_ACTION_USE_ON_FAMILIAR:
                        target_cmd = command->payload;
                        value = (target_cmd & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT;

                        action_kind = 0x15;

                        if (dispatch_dungeon_category_action(player->actor.tail.player.familiars[value],
                            select_item_record_pointer(target_cmd & LOG_VALUE_MASK), action_kind, 0) >= 0) {
                            return;
                        }
                        read_monster_script_entry();
                        return;
                    case LOG_ACTION_HOLD_ITEM:
                        begin_holding_item(player, motion, sprite, select_item_record_pointer(command->payload & LOG_VALUE_MASK));
                        return;
                    case LOG_ACTION_FAMILIAR_CALL:
                        selected_target = select_item_record_pointer(command->payload & LOG_VALUE_MASK);
                        call_actor = player;
                        call_motion = motion;
                        call_sprite = sprite;
                        angle_bits = command->payload;
                        target = selected_target;
                        angle_bits &= LOG_FAMILIAR_MASK;
                        angle_bits = (u32)angle_bits >> LOG_FAMILIAR_SHIFT;
                        request_familiar_deployment_change(call_actor, call_motion, call_sprite, target, angle_bits);
                        return;
                    case LOG_ACTION_FAMILIAR_RETURN:
                        call_actor = player;
                        angle_bits = command->payload;
                        angle_bits &= LOG_FAMILIAR_MASK;
                        angle_bits = (u32)angle_bits >> LOG_FAMILIAR_SHIFT;
                        call_motion = motion;
                        target = call_actor->familiar_items[angle_bits];
                        call_sprite = sprite;
                        request_familiar_deployment_change(call_actor, call_motion, call_sprite, target, angle_bits);
                        return;
                    case LOG_ACTION_FAMILIAR_FACING:
                        mode_cmd = command->payload;
                        set_linked_actor_octant_facing((mode_cmd & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT, mode_cmd & LOG_DIRECTION_MASK);
                        return;
                    case LOG_ACTION_FAMILIAR_BEHAVIOR:
                        item_cmd = command->payload;
                        set_linked_actor_code_and_mirror((item_cmd & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT, item_cmd & LOG_VALUE_MASK);
                        return;
                    case LOG_ACTION_FAMILIAR_ACTION:
                        spell_cmd = command->payload;
                        set_linked_actor_pending_value((spell_cmd & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT, spell_cmd & LOG_VALUE_MASK);
                        return;
                    case LOG_ACTION_FAMILIAR_FORMATION:
                        order_cmd = command->payload;
                        set_familiar_formation_offset((order_cmd & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT,
                            order_cmd & LOG_DIRECTION_MASK);
                        return;
                    case LOG_ACTION_SUMMON:
                        target = select_item_record_pointer(command->payload & LOG_VALUE_MASK, old_angle);
                        if (target->flags & ITEM_IN_USE) {
                            resolve_familiar_deployment_request(&player->actor, motion, sprite, target);
                        } else {
                            begin_familiar_summoning(player, motion, sprite, target);
                        }
                        return;
                    case LOG_ACTION_TARGETED_ACTION:
                        begin_targeted_player_action(&player->actor, motion, sprite, actor);
                        return;
                    case LOG_ACTION_POSE:
                        player->actor.action_timer =
                            command->payload & LOG_SCRIPT_VALUE_MASK;
                        begin_parameterized_actor_action(&player->actor, motion, sprite, player_facing_camera_direction_frames, 2);
                        return;
                    case LOG_ACTION_CALL_HANDLER:
                        actor_command_handlers[command->payload & LOG_SCRIPT_VALUE_MASK]();
                        return;
                    }
                }
            } else {
                active_actor_command_code = 0;
                if (input_flags & LOG_DEMO_FLOOR) {
                    if (dungeon_button_latch == 0) {
                        dungeon_button_latch = 1;
                        request_scene_dispatch_state(SCENE_TITLE);
                        return;
                    }
                    return;
                } else {
                    if (has_action_input_without_modifier() != 0) {
                        player->actor.action_data.halves.low = 0;
                    }
                    if ((player->actor.action_work.player.input_flags & PLAYER_ON_MENU_TILE) && (has_pending_actor_or_turn_action(actor) == 0)
                        && !(g_dungeon_status.flags & TURN_INPUT_HELD)) {
                        player->actor.action_work.player.input_flags &= ~PLAYER_ON_MENU_TILE;
                        if (lookup_definition_pair_value(sprite->tile_x, sprite->tile_y)
                            != 0) {
                            begin_player_menu_action(&player->actor, motion, sprite, create_cached_elevator_notice);
                            return;
                        }
                    }
                    if (input->buttons & PAD_SQUARE) {
                        begin_player_menu_action(&player->actor, motion, sprite, &submit_enabled_saved_display_value);
                        return;
                    }
                    if ((input->buttons & PAD_TRIANGLE) || !(input->buttons & (PAD_L2 | PAD_R2))
                        || (begin_familiar_command_selection(player, motion, sprite, ((input->buttons >> 1) ^ 1) & 1, 0)
                        == 0)) {
                        input_angle = resolve_player_input_facing(player->actor.action_count, &player->actor.action_work.player.input_flags,
                            &actor->facing);
                        if (input_angle != 0xFFF) {
                            actor->facing = input_angle;
                            if (!(input->buttons & PAD_TRIANGLE)) {
                                move_flags = player->actor.action_work.player.input_flags;
                                if (!(move_flags & PLAYER_TURNING)) {
                                    player->actor.action_work.player.input_flags = move_flags & ~PLAYER_LANDING_DUE;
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
                        button_bits = input->buttons;
                        if ((button_bits & (PAD_TRIANGLE | PAD_CIRCLE)) == 0x30) {
                            player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                            begin_player_wait_turn(&player->actor, motion, sprite, actor);
                            return;
                        }
                        button_flags = player->actor.action_work.player.input_flags;
                        angle_or_flags = button_flags & PLAYER_CROSS_HELD;
                        if (angle_or_flags != 0) {
                            angle_or_flags = button_bits & PAD_CROSS;
                            if (angle_or_flags == 0) {
                                player->actor.action_work.player.input_flags = button_flags & ~PLAYER_CROSS_HELD;
                            }
                        } else {
                            angle_or_flags = button_bits & PAD_CROSS;
                            if (angle_or_flags != 0) {
                                player->actor.action_work.player.input_flags = button_flags & ~PLAYER_LANDING_DUE;
                                if (!(input->buttons & PAD_CIRCLE)) {
                                    if (begin_front_tile_attack(player, motion, sprite, actor) != 0) {
                                        break;
                                    }
                                    return;
                                }
                                if (try_begin_lift_object(player, motion, sprite, actor) != 0) {
                                    return;
                                }
                            }
                        }
                        if (GAME_STATE->log.head.flags & (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) {
                            player->actor.action_data.halves.low = 0;
                        }
                        if (player->actor.action_id == ACTOR_STATE_NO_OP) {
                            player->actor.action_data.halves.low++;
                            if (player->actor.action_data.halves.low >= 0x3D) {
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
            if (turn_flags & PLAYER_LANDING_DUE) {
                player->actor.action_work.player.input_flags = turn_flags & ~PLAYER_LANDING_DUE;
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
