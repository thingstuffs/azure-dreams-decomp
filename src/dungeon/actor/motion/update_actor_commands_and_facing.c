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
#include "sdk/abs.h"



/* Handles actor commands, turns toward the requested direction, and updates the sprite. */
void update_actor_commands_and_facing(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    s16 status_value;
    s16 input_angle;
    s32 status_flags;
    u16 actor_flags;
    ActionLogEntry *command;
    GameWork *input = &g_game_work;
    s32 command_flags;

    if (player->actor.action_id != PLAYER_STATE_FROG_IDLE) {
        sprite->frameTable = actor_default_frames;
        select_record_entry_and_value(sprite,
            actor_default_frames[NEAREST_DIRECTION(input->view.camera_rotation.parts.viewAngle + actor_data->creature.facing)], 0);
        player->actor.action_id = PLAYER_STATE_FROG_IDLE;
        player->actor.action_work.player.input_flags &= ~PLAYER_WAKE_DUE;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        player->actor.action_phase = 0;
        player->actor.action_timer = 0;
        select_floor_entry_under_player(sprite, actor_data);
    }

    g_dungeon_status.flags &= ~TURN_FAST;
    status_value = actor_data->creature.hp_delta;
    if (status_value < 0) {
        begin_player_frog_hit_reaction(&player->actor, motion, sprite, actor_data);
        return;
    }
    if (status_value > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, actor_data);
    }

    if (actor_data->creature.property_flags & ACTOR_ATTACK_DODGED) {
        actor_data->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
    }

    actor_flags = player->actor.action_work.player.input_flags;
    if (!(actor_flags & PLAYER_ON_GROUND)) {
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
        command_flags = GAME_STATE->log.head.flags;
        if (command_flags & LOG_PLAYBACK) {
            player->actor.action_work.player.input_flags = actor_flags & ~PLAYER_LANDING_DUE;
            if (actor_flags & PLAYER_ON_MENU_TILE) {
                player->actor.action_work.player.input_flags = actor_flags & ~(PLAYER_LANDING_DUE | PLAYER_ON_MENU_TILE);
            }

            command = read_next_action_log_entry();
            if (command != 0) {
                input_angle = (command->action & 7) << 9;
                actor_data->creature.facing &= ANGLE_MASK;
                if (actor_data->creature.facing != input_angle) {
                    actor_data->creature.facing = actor_data->creature.facing & 0x800 ? actor_data->creature.facing | 0xF800 : actor_data->creature.facing & 0x7FF;
                    input_angle = input_angle & 0x800 ? input_angle | 0xF800 : input_angle & 0x7FF;
                    if (abs(actor_data->creature.facing - input_angle) > ANGLE_HALF_TURN) {
                        actor_data->creature.facing = (input_angle & ~ANGLE_MASK) | (actor_data->creature.facing & ANGLE_MASK);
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
                    case 8:
                        begin_player_frog_step(player, motion, sprite, actor_data);
                        return;
                    case 0x10:
                        begin_player_wait(&player->actor, motion, sprite, actor_data);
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
                (get_floor_marker_kind_at_tile(sprite->tile_x,
                    sprite->tile_y) != 0)) {
                player->actor.action_work.player.input_flags &= ~PLAYER_ON_MENU_TILE;
                begin_player_menu_action(&player->actor, motion, sprite, create_cached_elevator_notice);
                return;
            }

            if (input->buttons & PAD_SQUARE) {
                actor_data->creature.action_param = 2;
                dungeon_menu_action_state.argument = 2;
                begin_player_menu_action(&player->actor, motion, sprite, create_animated_selection_menu_owner);
                selected_item_record_alias.subject.item = NULL;
                {

                    player->wait_object = 0;
                    player->selected_familiar = 0;
                }
                return;
            }

            if (input->buttons & (PAD_L2 | PAD_R2)) {
                play_sound_if_enabled(AUDIO_REFUSED);
                return;
            }

            input_angle = resolve_player_input_facing(player->actor.action_count,
                &player->actor.action_work.player.input_flags, &actor_data->creature.facing);
            if (input_angle != 0xFFF) {
                actor_data->creature.facing = input_angle;
                if (!(input->buttons & PAD_TRIANGLE)) {
                    if (!(player->actor.action_work.player.input_flags & PLAYER_TURNING)) {
                        player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                        if (actor_data->creature.state_flags & ACTOR_CONFUSED) {
                            actor_data->creature.facing =
                                actor_data->creature.facing +
                                (generate_random_value() & 0xE00);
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

            if ((input->buttons & (PAD_TRIANGLE | PAD_CIRCLE)) == 0x30) {
                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                begin_player_wait(&player->actor, motion, sprite, actor_data);
                return;
            }

            if (player->actor.action_work.player.input_flags & PLAYER_CROSS_HELD) {
                if (!(input->buttons & PAD_CROSS)) {
                    player->actor.action_work.player.input_flags &= ~PLAYER_CROSS_HELD;
                }
            } else {
                if (input->buttons & PAD_CROSS) {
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
        sprite->frameTable = actor_default_frames;
        select_record_entry_and_value(sprite,
            actor_default_frames[VIEW_DIRECTION(actor_data->creature.facing)], 0);
    }
}
