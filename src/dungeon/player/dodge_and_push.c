#include "common.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "dungeon/effect/state.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/player/input.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"

/* The player beside another actor: the hop out of the way of an attack and back, and the push.
 *
 * Inferred to be one original file from its switch tables: they lie on the disc in the order of their routines,
 * and between two of them stands the filling word that the compiler writes only inside a file. */

/* Animate a hop and return to the entity's tile, then restore its facing and behavior. */
void update_actor_hop_and_return(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    PlayerActionHandler next_behavior;
    s16 frames_left;
    u16 return_duration;

    switch (player->actor.action_phase) {
    case HOP_RETURN_WAIT:
        player->actor.action_timer--;
        if (player->actor.action_timer >= 9) {
            return;
        }
        sprite->frameTable = player_hop_frames;
        set_sprite_animation_frame(sprite, player_hop_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        player->actor.action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        player->actor.action_phase++;
        play_sound_if_enabled(AUDIO_VERTICAL_MOTION);
        return;
    case HOP_RETURN_OUT:
        if (player->actor.action_timer != 0) {
            position->x.v += rcos(actor->creature.facing + ANGLE_QUARTER_TURN) << 6;
            position->y.v += rsin(actor->creature.facing + ANGLE_QUARTER_TURN) << 6;
            player->actor.height_offset.w.i = (0 - rsin(player->actor.action_timer << 8)) >> 8;
        }
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite->frameTable = player_landing_direction_frames;
        set_sprite_animation_frame(sprite, player_landing_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        player->actor.height_offset.w.i = 0;
        player->actor.action_phase++;
        return;
    case HOP_RETURN_PAUSE:
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        sprite->frameTable = player_hop_frames;
        set_sprite_animation_frame(sprite, player_hop_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        return_duration = 8;
        player->actor.action_timer = return_duration;
        player->actor.action_phase++;
        return;
    case HOP_RETURN_BACK:
        frames_left = player->actor.action_timer;
        if (frames_left != 0) {
            position->x.v += (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / frames_left;
            position->y.v +=
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / player->actor.action_timer;
            player->actor.height_offset.w.i = (0 - rsin(player->actor.action_timer << 8)) >> 8;
        }
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        player->actor.height_offset.w.i = 0;
        player->actor.action_phase++;
        sprite->frameTable = player_landing_direction_frames;
        set_sprite_animation_frame(sprite, player_landing_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        return;
    case HOP_RETURN_FINISH:
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.facing = player->saved_facing;
        if (actor->creature.state_flags & ACTOR_CARRYING) {
            next_behavior = &handle_carrying_player_input;
        } else {
            next_behavior = handle_player_input;
        }
        player->actor.action_callback.player_handler = next_behavior;
        actor->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
        player->actor.action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        player->actor.action_work.player.input_flags |= PLAYER_ON_GROUND;
        return;
    }
}

/* Updates actor movement and animation through the action states. */
void update_player_push(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 input_facing;
    s16 settle_frames;
    u16 anim_flags;
    ActorRecord *pushed_actor;
    ActorRecord *pushed;
    DungeonGlobalStatus *move_state;
    u16 turn_flags;

    switch (player->actor.action_phase) {
    case PLAYER_PUSH_IN_VAIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (sprite->frameTable != player_push_loop_frames) {
                sprite->frameTable = player_push_loop_frames;
                set_sprite_animation_frame(sprite, player_push_loop_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                           PLAYER_SPRITE_SLOT);
                return;
            }
        } else {
            input_facing = resolve_player_input_facing(
                player->actor.action_count, &player->actor.action_work.player.input_flags, &actor->creature.facing);
            if (input_facing == NO_INPUT_ANGLE) {
                return;
            }
            if (FACING_DIRECTION(actor->creature.facing) == FACING_DIRECTION(input_facing)) {
                return;
            }
            if (has_action_input_without_modifier() == 0) {
                return;
            }
        }
        player->actor.action_callback.player_handler = handle_player_input;
        return;
    case PLAYER_PUSH_LEAN:
        motion->velocity_x.w.i = dir_step_x[FACING_DIRECTION(actor->creature.facing)] * 8;
        motion->velocity_y.w.i = dir_step_y[FACING_DIRECTION(actor->creature.facing)] * 8;
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite->frameTable = player_push_frames;
        set_sprite_animation_frame(sprite, player_push_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        pushed_actor = player->carried_or_pushed_object;
        pushed_actor->creature.state_flags |= ACTOR_PUSH_PENDING;
        pushed_actor = player->carried_or_pushed_object;
        pushed_actor->creature.movement_facing = actor->creature.facing;
        pushed = player->carried_or_pushed_object;
        pushed->creature.target = actor;
        player->actor.action_phase++;
        return;
    case PLAYER_PUSH_SHOVE:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = player_push_move_direction_frames;
            set_sprite_animation_frame(sprite,
                                       player_push_move_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            player->actor.action_phase++;
        }
    /* fallthrough */
    case PLAYER_PUSH_MOVE:
        move_state = &g_dungeon_status;
        if (move_state->movement_frames_left != 0) {
            s32 x_delta;
            s32 x_offset;
            s32 y_delta;
            s32 y_offset;

            x_delta = tile_origin(sprite->tile_x);
            x_offset = dir_step_x[FACING_DIRECTION(actor->creature.facing)] * 16;
            x_offset += TILE_SIZE / 2;
            x_delta += x_offset;
            x_delta -= motion->x.w.i;
            motion->velocity_x.v = (x_delta << 16) / move_state->movement_frames_left;
            y_delta = tile_origin(sprite->tile_y);
            y_offset = dir_step_y[FACING_DIRECTION(actor->creature.facing)] * 16;
            y_offset += TILE_SIZE / 2;
            y_delta += y_offset;
            y_delta -= motion->y.w.i;
            motion->velocity_y.v = (y_delta << 16) / move_state->movement_frames_left;
        }
        if (!(move_state->movement_frames_left & 3)) {
            spawn_opposite_offset_effect(motion, actor->creature.facing);
        }
        move_state->movement_frames_left--;
        if (move_state->movement_frames_left > 0) {
            return;
        }
        move_state->movement_frames_left = 0;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        sprite->frameTable = player_push_loop_frames;
        set_sprite_animation_frame(sprite, player_push_loop_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        player->actor.action_timer = 2;
        player->actor.action_phase = PLAYER_PUSH_SETTLE;
        return;
    case PLAYER_PUSH_SETTLE:
        settle_frames = player->actor.action_timer;
        if (settle_frames != 0) {
            motion->velocity_x.v = (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 16) / settle_frames;
            motion->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 16) / player->actor.action_timer;
            if (player->actor.action_timer != 0) {
                player->actor.action_timer--;
                if (player->actor.action_timer == 0) {
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                }
            }
        }
        anim_flags = sprite->flags;
        if (!(anim_flags & SPRITE_OFFSCREEN)) {
            if (!(anim_flags & SPRITE_ANIM_DONE)) {
                return;
            }
            if (player->actor.action_timer != 0) {
                return;
            }
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        turn_flags = g_dungeon_status.flags;
        turn_flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        g_dungeon_status.flags = turn_flags;
        player->actor.action_callback.player_handler = handle_player_input;
        return;
    default:
        return;
    }
}
