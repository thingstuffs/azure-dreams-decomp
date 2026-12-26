#include "dungeon/player/actor_sprite_sources.h"
#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "slus.h"
#include "dungeon/system.h"
#include "dungeon/actor/animation.h"

struct SpriteFrameState;
#include "common.h"
#include "dungeon/system/random.h"
#include "engine/menu.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "engine/resource.h"

#include "dungeon/player.h"
#include "dungeon/item.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/input.h"
#include "dungeon/menu_cache_close.h"
#include "shared/pad_state.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"



/* Handles actor commands, turns toward the requested direction, and updates the sprite. */
void update_actor_commands_and_facing(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    s16 status_value;
    s16 input_angle;
    s32 status_flags;
    s32 turn_angle;
    s32 direction;
    s32 wrapped_angle;
    s32 signed_target;
    s32 signed_angle;
    s32 angle;
    u32 facing;
    s32 next_angle;
    s32 action_bit;
    s32 data_flags;
    s32 angle_distance;
    u32 input_flags;
    u16 old_angle;
    u16 actor_flags;
    u16 move_flags;
    u16 tail_flags;
    s16 *flags_ptr;
    ActionLogEntry *command;
    GameWork *input = &g_game_work;
    s32 command_flags;
    s32 idle_state = PLAYER_STATE_FROG_IDLE; /* The constant is held in the local idle_state because the original's register use does not match otherwise. */

    if (player->actor.action_id != idle_state) {
        sprite->frameTable = actor_default_frames;
        select_record_entry_and_value(sprite,
            actor_default_frames[NEAREST_DIRECTION(input->view.camera_rotation.parts.viewAngle + actor_data->facing)], 0);
        player->actor.action_id = idle_state;
        player->actor.action_work.player.input_flags &= ~PLAYER_WAKE_DUE;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        player->actor.action_phase = 0;
        player->actor.action_timer = 0;
        select_position_data_and_update_owner(sprite, actor_data);
    }

    g_dungeon_status.flags &= ~TURN_FAST;
    status_value = actor_data->hp_delta;
    if (status_value < 0) {
        run_saved_actor_action(&player->actor, motion, sprite, actor_data);
        return;
    }
    if (status_value > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, actor_data);
    }

    data_flags = actor_data->flags14;
    if (data_flags & ACTOR_ATTACK_DODGED) {
        actor_data->flags14 = data_flags & ~ACTOR_ATTACK_DODGED;
    }

    actor_flags = player->actor.action_work.player.input_flags;
    if (!(actor_flags & PLAYER_ON_GROUND)) {
        begin_player_frog_landing_state(&player->actor, motion, sprite, actor_data);
        return;
    }

    status_flags = actor_data->flags1C;
    if (status_flags & ACTOR_ASLEEP) {
        finish_paralyzed_actor_action(&player->actor, motion, sprite, actor_data);
        return;
    }

    if (!(g_dungeon_status.flags & TURN_INPUT_HELD)) {
        if (status_flags & ACTOR_PARALYZED) {
            begin_action_33_and_dispatch(&player->actor, motion, sprite, actor_data);
            return;
        }
        command_flags = GAME_STATE->log.head.flags;
        if (command_flags & LOG_PLAYBACK) {
            player->actor.action_work.player.input_flags = actor_flags & ~PLAYER_LANDING_DUE;
            if (actor_flags & PLAYER_ON_MENU_TILE) {
                player->actor.action_work.player.input_flags = actor_flags & ~(PLAYER_LANDING_DUE | PLAYER_ON_MENU_TILE);
            }

            command = advance_monster_timed_sequence();
            if (command != 0) {
                struct { signed int value : 24; } target_angle = {0};
                direction = command->action & 7;
                old_angle = actor_data->facing;
                if ((s8)direction < 0) {
                    direction = -direction;
                }
                direction &= 0xFF;
                turn_angle = direction << 9;
                target_angle.value = turn_angle;
                angle = old_angle & ANGLE_MASK;
                actor_data->facing = angle;

                if (angle != target_angle.value) {
                    wrapped_angle = old_angle & ANGLE_HALF_TURN;
                    if (!wrapped_angle) {
                        wrapped_angle = old_angle & 0x7FF;
                    } else {
                        wrapped_angle = angle | 0xF800;
                    }
                    actor_data->facing = wrapped_angle;

                    wrapped_angle = turn_angle & ANGLE_HALF_TURN;
                    if (!wrapped_angle) {
                        wrapped_angle = turn_angle & 0x7FF;
                    } else {
                        wrapped_angle = turn_angle | 0xF800;
                    }
                    turn_angle = wrapped_angle;
                    angle = turn_angle << 16;
                    signed_target = angle >> 16;
                    signed_angle = actor_data->facing;
                    angle = (u16)actor_data->facing;
                    angle_distance = signed_angle - signed_target;
                    if (angle_distance < 0) {
                        angle_distance = 0 - angle_distance;
                    }
                    if (angle_distance > ANGLE_HALF_TURN) {
                        actor_data->facing =
                        ((turn_angle & ~ANGLE_MASK) | (angle & ANGLE_MASK));
                    }
                    signed_angle = actor_data->facing;
                    facing = (u16)actor_data->facing;
                    next_angle = signed_target < signed_angle;
                    if (!next_angle) {
                        next_angle = facing + ANGLE_STEP;
                    } else {
                        next_angle = facing - ANGLE_STEP;
                    }
                    actor_data->facing = next_angle;
                    read_monster_script_entry();
                } else {
                    active_actor_command_code = command->action & LOG_ACTION_CODE_MASK;
                    switch (active_actor_command_code) {
                    case 8:
                        update_actor_movement_and_map_flags(player, motion, sprite, actor_data);
                        return;
                    case 0x10:
                        begin_action_33_and_dispatch(&player->actor, motion, sprite, actor_data);
                        return;
                    case 0x18:
                        begin_actor_attack(&player->actor, motion, sprite, actor_data);
                        break;
                    case 0xD8:
                        actor_command_handlers[command->payload & LOG_SCRIPT_VALUE_MASK]();
                        break;
                    }
                }
            } else {
                return;
            }
        } else {
            active_actor_command_code = 0;
            if (command_flags & LOG_DEMO_FLOOR) {
                request_scene_dispatch_state(SCENE_TITLE);
                return;
            }

            if (has_action_input_without_modifier() != 0) {
                player->actor.action_data.halves.low = 0;
            }

            if ((player->actor.action_work.player.input_flags & PLAYER_ON_MENU_TILE) &&
                (has_pending_actor_or_turn_action(actor_data) == 0) &&
                !(g_dungeon_status.flags & TURN_INPUT_HELD) &&
                (lookup_definition_pair_value(sprite->tile_x,
                    sprite->tile_y) != 0)) {
                player->actor.action_work.player.input_flags &= ~PLAYER_ON_MENU_TILE;
                begin_player_menu_action(&player->actor, motion, sprite, create_cached_elevator_notice);
                return;
            }

            if (input->buttons & PAD_SQUARE) {
                actor_data->action_param = 2;
                dungeon_menu_action_state.argument = 2;
                begin_player_menu_action(&player->actor, motion, sprite, create_animated_selection_menu_owner);
                selected_item_record_alias.subject.item = NULL;
                {

                    player->wait_object = 0;
                    player->selected_familiar = 0;
                }
                return;
            }

            flags_ptr = &player->actor.action_work.player.input_flags;
            if (input->buttons & (PAD_L2 | PAD_R2)) {
                play_sound_if_enabled(AUDIO_REFUSED);
                return;
            }

            input_angle = resolve_player_input_facing(player->actor.action_count,
                flags_ptr, &actor_data->facing);
            if (input_angle != 0xFFF) {
                actor_data->facing = input_angle;
                if (!(input->buttons & PAD_TRIANGLE)) {
                    move_flags = player->actor.action_work.player.input_flags;
                    if (!(move_flags & PLAYER_TURNING)) {
                        player->actor.action_work.player.input_flags = move_flags & ~PLAYER_LANDING_DUE;
                        if (actor_data->flags1C & ACTOR_CONFUSED) {
                            actor_data->facing =
                                actor_data->facing +
                                (generate_random_value() & 0xE00);
                        }
                        update_actor_movement_and_map_flags(player, motion, sprite, actor_data);
                        if (player->actor.action_id != PLAYER_STATE_FROG_IDLE) {
                            return;
                        }
                    } else {
                        player->actor.action_timer = 0;
                    }
                } else {
                    player->actor.action_timer = 0;
                }
            }

            input_flags = input->buttons;
            if ((input_flags & (PAD_TRIANGLE | PAD_CIRCLE)) == 0x30) {
                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                begin_action_33_and_dispatch(&player->actor, motion, sprite, actor_data);
                return;
            }

            tail_flags = player->actor.action_work.player.input_flags;
            action_bit = tail_flags & PLAYER_CROSS_HELD;
            if (action_bit != 0) {
                action_bit = input_flags & PAD_CROSS;
                if (action_bit == 0) {
                    player->actor.action_work.player.input_flags = tail_flags & ~PLAYER_CROSS_HELD;
                }
            } else {
                action_bit = input_flags & PAD_CROSS;
                if (action_bit != 0) {
                    player->actor.action_work.player.input_flags = tail_flags & ~PLAYER_LANDING_DUE;
                    if (begin_actor_attack(&player->actor, motion, sprite, actor_data) != 0) {
                        return;
                    }
                }
            }
        }
    }
    tail_flags = player->actor.action_work.player.input_flags;
    if (tail_flags & PLAYER_LANDING_DUE) {
        player->actor.action_work.player.input_flags = tail_flags & ~PLAYER_LANDING_DUE;
        sprite->frameTable = actor_default_frames;
        select_record_entry_and_value(sprite,
            actor_default_frames[VIEW_DIRECTION(actor_data->facing)], 0);
    }
}
