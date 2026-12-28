#include "shared/dungeon_status.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "dungeon/data.h"




#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/position.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/pad_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"
#include "shared/action_log_codes.h"
#include "dungeon/player/action_handlers_data.h"

/* Update movement state, position, and animation from the movement result. */
void try_move_player(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    GameWork *dungeon_state = &g_game_work;
    u8 *alt_anim;
    s16 move_result;
    u16 direction_index;
    s32 update_mask;
    s16 blocked_ticks;

    move_result = classify_adjacent_tile_height(actor->creature.facing, motion, sprite,
                                actor->creature.ground_height, HEIGHT_STEP);
    if (move_result > STEP_NONE) {
        u8 x;

        player->actor.action_phase = 0;
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        direction_index = FACING_DIRECTION(actor->creature.facing);
        x = sprite->tile_x;
        x += dir_step_x[direction_index];
        sprite->tile_x = x;
        sprite->tile_y =
            (sprite->tile_y + dir_step_y[direction_index]);
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        g_dungeon_status.flags |= TURN_PLAYER_STEP;
        player->actor.action_callback.handler = 0;

        if (move_result != STEP_DROP) {
            /* BYTES: the flag word keeps its own name; read as GAME_STATE->log.head.flags it changes the registers of the whole routine. */
            if ((system_update_flags & LOG_RESTORE) ||
                (((dungeon_state->buttons & PAD_CIRCLE) != 0) &&
                 ((player->actor.action_work.player.input_flags & PLAYER_WAKE_DUE) == 0) &&
                 check_fast_turn_allowed())) {
                g_dungeon_status.flags |= TURN_FAST;
                if (sprite->frameTable != player_move_frames) {
                    sprite->frameTable = player_move_frames;
                    set_sprite_animation_frame(
                        sprite,
                        player_move_frames[NEAREST_DIRECTION(dungeon_state->view.camera_rotation.parts.viewAngle + actor->creature.facing)],
                        0, 1);
                }
            }
        }

        if ((g_dungeon_status.flags & TURN_FAST) || (move_result == STEP_LEVEL)) {
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            if (!(g_dungeon_status.flags & TURN_FAST) &&
                ((active_actor_command_code == 8) || (active_actor_command_code == 0))) {
                if (sprite->frameTable != player_push_start_frames) {
                    void *anim_sprite;
                    anim_sprite = sprite;
                    sprite->frameTable = player_push_start_frames;
                    set_sprite_animation_frame(
                        anim_sprite,
                        player_push_start_frames[VIEW_DIRECTION(actor->creature.facing)],
                        0, 1);
                }
            }
            player->actor.action_id = ACTOR_STATE_WALK;
            dungeon_status_movement_frames_alias[0] = 8;
        } else {
            ActorRecord *flag_actor;

            player->actor.action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
            if (move_result < STEP_DROP) {
                player->actor.action_work.player.input_flags |= PLAYER_LANDING_DUE;
            } else if ((move_result == STEP_DOWN) || (move_result == STEP_DROP)) {
                player->actor.action_phase = PLAYER_HOP_LOW_BEGIN;
            }
            check_tile_entry_at_adjusted_height(player, motion, sprite, actor);
            dungeon_status_movement_frames_alias[0] = 8;
            if (sprite->frameTable == player_push_start_frames) {
                sprite->flags |= SPRITE_ANIM_DONE;
                update_player_height_step(&player->actor, motion, sprite, actor);
            } else {
                sprite->frameTable = actor_attack_frames;
                set_sprite_animation_frame(
                    sprite,
                    actor_attack_frames[VIEW_DIRECTION(actor->creature.facing)],
                    0, 1);
            }
            player->actor.action_id = ACTOR_STATE_HOP_TO_TILE;
            flag_actor = actor;
            flag_actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
            append_packed_action_record(actor, LOG_ACTION_MOVE, 0, 0);
            return;
        }
        append_packed_action_record(actor, LOG_ACTION_MOVE, 0, 0);
        update_mask = ACTOR_REFRESH_GROUND;
    } else {
        SpriteFrameState *idle_sprite;

        if (move_result < STEP_NONE) {
            if ((system_update_flags & LOG_PLAYBACK) ||
                (blocked_ticks = player->actor.action_timer + 1,
                 player->actor.action_timer = blocked_ticks,
                 blocked_ticks >= 0x15)) {
                begin_player_push(player, motion, sprite, actor, move_result);
                if (player->actor.action_phase >= PLAYER_PUSH_LEAN) {
                    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
                    return;
                }
            }
            return;
        }

        idle_sprite = sprite;
        idle_sprite->frameTable = player_wait_frames;
        set_sprite_animation_frame(
            idle_sprite,
            player_wait_frames[NEAREST_DIRECTION(dungeon_state->view.camera_rotation.parts.viewAngle + actor->creature.facing)],
            0, 1);
        player->actor.action_callback.player_handler = handle_player_input;
        return;
    }
    actor->creature.state_flags |= update_mask;
    g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
    restore_actor_script_when_unblocked();
    check_tile_entry_at_adjusted_height(player, motion, sprite, actor);
    if (!(system_update_flags & LOG_SCRIPTED_SCENE)) {
        return;
    }

    if (active_actor_command_code == 0xF0) {
        SpriteFrameState *turn_sprite;

        if (sprite->frameTable == player_move_frames) {
            g_dungeon_status.movement_frames_left >>= 1;
            return;
        }
        turn_sprite = sprite;
        turn_sprite->frameTable = player_move_frames;
        set_sprite_animation_frame(
            turn_sprite,
            *(player_move_frames +
                    VIEW_DIRECTION(actor->creature.facing)),
            0, 1);
        g_dungeon_status.movement_frames_left >>= 1;
        return;
    }

    if (active_actor_command_code == 0xF8) {
        alt_anim = player_push_start_frames + 8;
        player->actor.action_work.player.input_flags |= PLAYER_WAKE_DUE;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        if (sprite->frameTable == alt_anim) {
            g_dungeon_status.movement_frames_left >>= 1;
            return;
        }
        sprite->frameTable = alt_anim;
        set_sprite_animation_frame(
            sprite,
            alt_anim[VIEW_DIRECTION(actor->creature.facing)],
            0, 1);
        g_dungeon_status.movement_frames_left >>= 1;
        return;
    }

    if (active_actor_command_code == 0xE8) {
        sprite->frameTable = player_damage_frames;
        set_sprite_animation_frame(
            sprite,
            player_damage_frames[VIEW_DIRECTION(actor->creature.facing)],
            1, 1);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        direction_index = FACING_DIRECTION(actor->creature.facing);
        sprite->tile_x -= dir_step_x[direction_index] * 2;
        sprite->tile_y -= dir_step_y[direction_index] * 2;
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        g_dungeon_status.movement_frames_left >>= 1;
        return;
    }

    if (active_actor_command_code == 0xE0) {
        u8 x;

        sprite->frameTable = player_put_down_frames;
        set_sprite_animation_frame(
            sprite,
            player_put_down_frames[VIEW_DIRECTION(actor->creature.facing)],
            1, 1);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        direction_index = FACING_DIRECTION(actor->creature.facing);
        x = sprite->tile_x;
        x -= dir_step_x[direction_index];
        sprite->tile_x = x;
        sprite->tile_y -= dir_step_y[direction_index];
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
    }
}
