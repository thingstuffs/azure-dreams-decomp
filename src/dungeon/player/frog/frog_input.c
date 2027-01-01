#include "common.h"
#include "sdk/abs.h"
#include "shared/action_log_codes.h"
#include "shared/actor_status_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/pad_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "engine/menu.h"
#include "engine/resource.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/item.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/menu/state.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/player/input.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"
#include "slus.h"

/* The input of the player who is a frog, and the wait that it starts.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Handles actor commands, turns toward the requested direction, and updates the sprite. */
void update_actor_commands_and_facing(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                      ActorRecord *actor_data) {
    s16 hp_delta;
    s16 input_angle;
    s32 status_flags;
    u16 input_flags;
    ActionLogEntry *command;
    GameWork *input = &g_game_work;
    s32 log_flags;

    if (player->actor.action_id != PLAYER_STATE_FROG_IDLE) {
        sprite->frameTable = player_frog_direction_frames;
        select_record_entry_and_value(sprite,
                                      player_frog_direction_frames[VIEW_DIRECTION(actor_data->creature.facing)], 0);
        player->actor.action_id = PLAYER_STATE_FROG_IDLE;
        player->actor.action_work.player.input_flags &= ~PLAYER_WAKE_DUE;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        player->actor.action_phase = 0;
        player->actor.action_timer = 0;
        select_floor_entry_under_player(sprite, actor_data);
    }

    g_dungeon_status.flags &= ~TURN_FAST;
    hp_delta = actor_data->creature.hp_delta;
    if (hp_delta < 0) {
        begin_player_frog_hit_reaction(&player->actor, motion, sprite, actor_data);
        return;
    }
    if (hp_delta > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, actor_data);
    }

    if (actor_data->creature.property_flags & ACTOR_ATTACK_DODGED) {
        actor_data->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
    }

    input_flags = player->actor.action_work.player.input_flags;
    if (!(input_flags & PLAYER_ON_GROUND)) {
        begin_player_frog_landing_state(&player->actor, motion, sprite, actor_data);
        return;
    }

    status_flags = actor_data->creature.state_flags;
    if (status_flags & ACTOR_ASLEEP) {
        begin_player_frog_sleep(&player->actor, motion, sprite, actor_data);
        return;
    }

    if (!(g_dungeon_status.flags & TURN_INPUT_HELD)) {
        if (status_flags & ACTOR_PARALYZED) {
            begin_player_wait(&player->actor, motion, sprite, actor_data);
            return;
        }
        log_flags = GAME_STATE->log.head.flags;
        if (log_flags & LOG_PLAYBACK) {
            player->actor.action_work.player.input_flags = input_flags & ~PLAYER_LANDING_DUE;
            if (input_flags & PLAYER_ON_MENU_TILE) {
                player->actor.action_work.player.input_flags =
                    input_flags & ~(PLAYER_LANDING_DUE | PLAYER_ON_MENU_TILE);
            }

            command = read_next_action_log_entry();
            if (command != NULL) {
                input_angle = (command->action & DIRECTION_MASK) << DIRECTION_SHIFT;
                actor_data->creature.facing &= ANGLE_MASK;
                if (actor_data->creature.facing != input_angle) {
                    actor_data->creature.facing = (actor_data->creature.facing & ANGLE_HALF_TURN)
                                                      ? (actor_data->creature.facing | FACING_SIGN_BITS)
                                                      : (actor_data->creature.facing & (ANGLE_HALF_TURN - 1));
                    input_angle = (input_angle & ANGLE_HALF_TURN) ? (input_angle | FACING_SIGN_BITS)
                                                                  : (input_angle & (ANGLE_HALF_TURN - 1));
                    if (abs(actor_data->creature.facing - input_angle) > ANGLE_HALF_TURN) {
                        actor_data->creature.facing =
                            (input_angle & ~ANGLE_MASK) | (actor_data->creature.facing & ANGLE_MASK);
                    }
                    if (input_angle < actor_data->creature.facing) {
                        actor_data->creature.facing -= ANGLE_STEP;
                    } else {
                        actor_data->creature.facing += ANGLE_STEP;
                    }
                    step_back_action_log();
                } else {
                    active_actor_command_code = command->action & LOG_ACTION_CODE_MASK;
                    switch (active_actor_command_code) {
                    case LOG_ACTION_MOVE:
                        begin_player_frog_step(player, motion, sprite, actor_data);
                        return;
                    case LOG_ACTION_WAIT:
                        begin_player_wait(&player->actor, motion, sprite, actor_data);
                        return;
                    case LOG_ACTION_ATTACK:
                        begin_actor_attack(&player->actor, motion, sprite, actor_data);
                        break;
                    case LOG_ACTION_CALL_HANDLER:
                        actor_command_handlers[command->payload & LOG_SCRIPT_VALUE_MASK]();
                        break;
                    }
                }
            } else {
                return;
            }
        } else {
            active_actor_command_code = 0;
            if (log_flags & LOG_DEMO_FLOOR) {
                request_scene_dispatch_state(SCENE_TITLE);
                return;
            }

            if (has_action_input_without_modifier() != 0) {
                player->actor.action_data.halves.low = 0;
            }

            if ((player->actor.action_work.player.input_flags & PLAYER_ON_MENU_TILE) &&
                (has_pending_actor_or_turn_action(actor_data) == 0) &&
                !(g_dungeon_status.flags & TURN_INPUT_HELD) &&
                (get_floor_marker_kind_at_tile(sprite->tile_x,
                                               sprite->tile_y) != FLOOR_MARKER_NONE)) {
                player->actor.action_work.player.input_flags &= ~PLAYER_ON_MENU_TILE;
                begin_player_menu_action(&player->actor, motion, sprite, create_cached_elevator_notice);
                return;
            }

            if (input->controller.held & PAD_SQUARE) {
                actor_data->creature.action_param = MENU_ACTOR_PLAYER;
                dungeon_menu_action_state.argument = MENU_ACTOR_PLAYER;
                begin_player_menu_action(&player->actor, motion, sprite, create_animated_selection_menu_owner);
                selected_item_record_alias.subject.item = NULL;
                player->wait_object = NULL;
                player->selected_familiar = NULL;
                return;
            }

            if (input->controller.held & (PAD_L2 | PAD_R2)) {
                play_sound_if_enabled(AUDIO_REFUSED);
                return;
            }

            input_angle =
                resolve_player_input_facing(player->actor.action_count, &player->actor.action_work.player.input_flags,
                                            &actor_data->creature.facing);
            if (input_angle != NO_INPUT_ANGLE) {
                actor_data->creature.facing = input_angle;
                if (!(input->controller.held & PAD_TRIANGLE)) {
                    if (!(player->actor.action_work.player.input_flags & PLAYER_TURNING)) {
                        player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                        if (actor_data->creature.state_flags & ACTOR_CONFUSED) {
                            actor_data->creature.facing +=
                                generate_random_value() & (DIRECTION_MASK << DIRECTION_SHIFT);
                        }
                        begin_player_frog_step(player, motion, sprite, actor_data);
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

            if ((input->controller.held & (PAD_TRIANGLE | PAD_CIRCLE)) ==
                (PAD_TRIANGLE | PAD_CIRCLE)) {
                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                begin_player_wait(&player->actor, motion, sprite, actor_data);
                return;
            }

            if (player->actor.action_work.player.input_flags & PLAYER_CROSS_HELD) {
                if (!(input->controller.held & PAD_CROSS)) {
                    player->actor.action_work.player.input_flags &= ~PLAYER_CROSS_HELD;
                }
            } else {
                if (input->controller.held & PAD_CROSS) {
                    player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                    if (begin_actor_attack(&player->actor, motion, sprite, actor_data) != 0) {
                        return;
                    }
                }
            }
        }
    }
    if (player->actor.action_work.player.input_flags & PLAYER_LANDING_DUE) {
        player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
        sprite->frameTable = player_frog_direction_frames;
        select_record_entry_and_value(sprite,
                                      player_frog_direction_frames[VIEW_DIRECTION(actor_data->creature.facing)], 0);
    }
}

/* Pass the turn and try to log a wait. Restores are fast. Circle speeds up play outside scripts and playback if
 * menus are allowed and no awake enemy with MP is within four tiles. */
void begin_player_wait(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                       ActorRecord *actor) {
    s32 action = 0x33;
    ActorRecord *log_actor;

    body->action_id = action;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    log_actor = actor;

    if ((GAME_STATE->log.head.flags & LOG_RESTORE) ||
        ((g_game_work.controller.held & PAD_CIRCLE) && check_fast_turn_allowed())) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    append_packed_action_record(log_actor, LOG_ACTION_WAIT, 0, 0);
}
