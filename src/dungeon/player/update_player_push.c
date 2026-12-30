#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/effect/state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/player/input.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/terrain_surface_height_api.h"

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
