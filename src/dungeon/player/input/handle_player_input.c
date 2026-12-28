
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
#include "sdk/abs.h"

/* Handles actor commands, movement, and facing updates. */
void handle_player_input(PlayerRecord *player, ObjectPosition *motion, register SpriteFrameState *sprite, ActorRecord *actor) {

    s16 input_angle;
    s16 value; /* the pending HP change, then the familiar slot of a recorded command */
    s32 angle_bits;
    u16 action_flags;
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
        select_floor_entry_under_player(sprite, actor);
    }
    g_dungeon_status.flags &= ~TURN_FAST;
    value = actor->creature.hp_delta;
    if ((value < 0) || (player->damage_reaction_flags & PLAYER_DAMAGE_REACTION_DUE)) {
        begin_player_damage_reaction(player, motion, sprite, actor);
        return;
    }
    if (value > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, actor);
    }
    if (actor->creature.property_flags & ACTOR_ATTACK_DODGED) {
        begin_player_dodge(player, motion, sprite, actor);
        return;
    }
    if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
        begin_player_landing(&player->actor, motion, sprite, actor);
        return;
    }
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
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
            if (actor->creature.state_flags & ACTOR_PARALYZED) {
                if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK) && (input->buttons & PAD_SQUARE)) {
                    actor->creature.action_param = 2;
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
                }
                command = read_next_action_log_entry();
                if (command == NULL) {
                    return;
                }
                input_angle = (command->action & 7) << 9;
                actor->creature.facing &= ANGLE_MASK;
                if (actor->creature.facing != input_angle) {
                    actor->creature.facing = actor->creature.facing & 0x800 ? actor->creature.facing | 0xF800 : actor->creature.facing & 0x7FF;
                    input_angle = input_angle & 0x800 ? input_angle | 0xF800 : input_angle & 0x7FF;
                    if (abs(actor->creature.facing - input_angle) > ANGLE_HALF_TURN) {
                        actor->creature.facing = (input_angle & ~ANGLE_MASK) | (actor->creature.facing & ANGLE_MASK);
                    }
                    if (input_angle < actor->creature.facing) {
                        actor->creature.facing -= ANGLE_STEP;
                    } else {
                        actor->creature.facing += ANGLE_STEP;
                    }
                    step_back_action_log();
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
                            step_back_action_log();
                            return;
                        }
                        advance_action_log_cursor();
                        return;
                    case LOG_ACTION_USE_ON_FAMILIAR:
                        target_cmd = command->payload;
                        value = (target_cmd & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT;

                        action_kind = 0x15;

                        if (dispatch_dungeon_category_action(player->actor.tail.player.familiars[value],
                            select_item_record_pointer(target_cmd & LOG_VALUE_MASK), action_kind, 0) >= 0) {
                            return;
                        }
                        step_back_action_log();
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
                        set_familiar_ai_mode((item_cmd & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT, item_cmd & LOG_VALUE_MASK);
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
                        target = select_item_record_pointer(command->payload & LOG_VALUE_MASK);
                        if (target->flags & ITEM_IN_USE) {
                            try_begin_familiar_removal(&player->actor, motion, sprite, target);
                        } else {
                            begin_familiar_summoning(player, motion, sprite, target);
                        }
                        return;
                    case LOG_ACTION_TARGETED_ACTION:
                        begin_player_familiar_fusion(&player->actor, motion, sprite, actor);
                        return;
                    case LOG_ACTION_POSE:
                        player->actor.action_timer =
                            command->payload & LOG_SCRIPT_VALUE_MASK;
                        begin_player_directed_pose(&player->actor, motion, sprite, player_facing_camera_direction_frames, 2);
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
                        if (get_floor_marker_kind_at_tile(sprite->tile_x, sprite->tile_y)
                            != 0) {
                            begin_player_menu_action(&player->actor, motion, sprite, create_cached_elevator_notice);
                            return;
                        }
                    }
                    if (input->buttons & PAD_SQUARE) {
                        begin_player_menu_action(&player->actor, motion, sprite, &create_selection_menu_with_saved_value);
                        return;
                    }
                    if ((input->buttons & PAD_TRIANGLE) || !(input->buttons & (PAD_L2 | PAD_R2))
                        || (begin_familiar_command_selection(player, motion, sprite, ((input->buttons >> 1) ^ 1) & 1, 0)
                        == 0)) {
                        input_angle = resolve_player_input_facing(player->actor.action_count, &player->actor.action_work.player.input_flags,
                            &actor->creature.facing);
                        if (input_angle != 0xFFF) {
                            actor->creature.facing = input_angle;
                            if (!(input->buttons & PAD_TRIANGLE)) {
                                if (!(player->actor.action_work.player.input_flags & PLAYER_TURNING)) {
                                    player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                                    if (actor->creature.state_flags & ACTOR_CONFUSED) {
                                        actor->creature.facing =
                                            (actor->creature.facing + (generate_random_value() & 0xE00));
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
                        if ((input->buttons & (PAD_TRIANGLE | PAD_CIRCLE)) == 0x30) {
                            player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                            begin_player_wait_turn(&player->actor, motion, sprite, actor);
                            return;
                        }
                        if (player->actor.action_work.player.input_flags & PLAYER_CROSS_HELD) {
                            if (!(input->buttons & PAD_CROSS)) {
                                player->actor.action_work.player.input_flags &= ~PLAYER_CROSS_HELD;
                            }
                        } else {
                            if (input->buttons & PAD_CROSS) {
                                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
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
            if (player->actor.action_work.player.input_flags & PLAYER_LANDING_DUE) {
                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                sprite->frameTable = player_landing_frame_set;
                set_sprite_animation_frame(sprite, player_landing_frame_set[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
            }
        }
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = player_wait_frames;
            set_sprite_animation_frame(sprite, player_wait_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        }
    }
}
