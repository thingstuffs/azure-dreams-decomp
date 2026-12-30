#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/monster/garuda_frames.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/level/room_count_data.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/audio_commands.h"

/* Garuda flies off with the actor ahead and lands beside it on a random tile, outside the player's room if there are
 * two or more. After 63 failed tries the actor goes back. */
void update_garuda_abduct(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectPosition *target_motion;
    s16 saved_x;
    s16 saved_y;
    s16 launch_ticks;
    s32 room_index;
    s16 landing_height;
    s32 direction;
    s16 carrier_tile_blocked;
    s32 reverse_angle;
    s32 attempts;
    s16 target_height;
    u32 state;
    u32 target_flags;
    s32 launch_duration;
    u32 final_tile_y;
    u32 height_adjust;
    SpriteFrameState *target_sprite;
    ActorRecord *target;
    ActorRecord *target_actor;
    s16 angle_or_duration;

    target = body->tail.scratch.garuda.target;
    state = body->action_phase;
    target_actor = target;
    target_motion = NODE_HEADER(target)->position;
    target_sprite = NODE_HEADER(target)->sprite;
    switch (state) {
    case GARUDA_ABDUCT_BEGIN:
        body->tail.scratch.garuda.saved_handler = target_actor->action_callback.handler;
        if (target->creature.state_flags & ACTOR_HOVERING) {
            body->action_state_flags |= GARUDA_TARGET_HOVERS;
        } else {
            body->action_state_flags &= ~GARUDA_TARGET_HOVERS;
        }
        if (target_actor->action_state_flags & ACTION_NO_GRAVITY) {
            body->action_state_flags |= GARUDA_TARGET_NO_GRAVITY;
        } else {
            body->action_state_flags &= ~GARUDA_TARGET_NO_GRAVITY;
        }
        if (target_actor->action_state_flags & ACTION_NO_LANDING) {
            body->action_state_flags |= GARUDA_TARGET_NO_LANDING;
        } else {
            body->action_state_flags &= ~GARUDA_TARGET_NO_LANDING;
        }
        target_actor->action_callback.handler = NULL;
        target_flags = target->creature.state_flags;
        target_sprite = NODE_HEADER(target)->sprite;
        update_map_cell_flags_with_item_limit(target_sprite->tile_x, target_sprite->tile_y,
                                              (target_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                                 : TILE_OTHER_SIDE_COUNT_MASK);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                              (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                  ? TILE_PLAYER_SIDE_COUNT_MASK
                                                  : TILE_OTHER_SIDE_COUNT_MASK);
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        direction = FACING_DIRECTION(actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            if (target_sprite->flags & SPRITE_OFFSCREEN) {
                body->action_timer = 0;
                body->action_phase = GARUDA_ABDUCT_CARRY_OFF;
                return;
            }
        }
        body->action_timer = 12;
        launch_duration = 12;
        position->velocity_x.v = (dir_step_x[direction] << 22) / launch_duration;
        position->velocity_y.v = (dir_step_y[direction] << 22) / body->action_timer;
        position->velocity_z.v = 0;
        target->creature.state_flags &= ~ACTOR_HOVERING;
        target_actor->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        SELECT_VIEW_FRAMES(sprite, garuda_abduct_launch_frames, actor->creature.facing);
        body->action_phase++;
    /* fallthrough */
    case GARUDA_ABDUCT_APPROACH:
        launch_ticks = --body->action_timer;
        if (launch_ticks == 8) {
            position->velocity_z.v = ((target_motion->z.w.i - actor->creature.ground_height -
                                       entity_height_offsets[target->creature.species] + 16)
                                      << 16) /
                                     launch_ticks;
            target_actor->height_offset.parts.high += target->creature.ground_height;
            target->creature.ground_height = 0;
        }
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = 0;
        position->velocity_z.v = WORLD_UNITS(-4);
        play_sound_if_enabled(AUDIO_LIFT_OFF);
        body->action_timer = 16;
        SELECT_VIEW_FRAMES(sprite, garuda_abduct_flight_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case GARUDA_ABDUCT_CARRY_OFF:
        position->velocity_z.v += WORLD_UNITS(-2);
        height_adjust = entity_height_offsets[target->creature.species];
        target_actor->height_offset.parts.high = (position->z.w.i + height_adjust) - 16;
        body->action_timer--;
        if (body->action_timer > 0) {
            if (!(target_sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        saved_x = target_sprite->tile_x;
        attempts = 0x40;
        reverse_angle = actor->creature.facing;
        saved_y = target_sprite->tile_y;
        reverse_angle = (reverse_angle + ANGLE_HALF_TURN) & ANGLE_MASK;
        direction = reverse_angle >> DIRECTION_SHIFT;
        for (;;) {
            attempts -= 1;
            if (attempts <= 0) {
                target_sprite->tile_x = saved_x;
                target_sprite->tile_y = saved_y;
                goto place_actors;
            }
            room_index = select_dungeon_spawn_tile(&target_sprite->tile_x, &target_sprite->tile_y);
            if (room_index < 0) {
                continue;
            }
            if (room_index == reference_tile_object.room_index && dungeon_room_count >= RELOCATION_MIN_ROOMS_TO_AVOID) {
                continue;
            }
            carrier_tile_blocked = is_neighbor_tile_blocked(target_sprite->tile_x, target_sprite->tile_y, direction);
            if (carrier_tile_blocked != 0) {
                continue;
            }
            target_sprite->room_index = room_index;
            sprite->room_index = room_index;
            sprite->tile_x = target_sprite->tile_x + dir_step_x[direction];
            sprite->tile_y = target_sprite->tile_y + dir_step_y[direction];
            landing_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                           position->z.w.i - 128);
            actor->creature.ground_height = landing_height;
            if (landing_height > TERRAIN_NO_FLOOR) {
                continue;
            }
            target_height = sample_terrain_surface_height(tile_center(target_sprite->tile_x),
                                                          tile_center(target_sprite->tile_y),
                                                          position->z.w.i - 128);
            target->creature.ground_height = target_height;
            if (target_height > TERRAIN_NO_FLOOR) {
                continue;
            }
            if (actor->creature.ground_height == target_height) {
                break;
            }
        }
place_actors:
        position->x.v = target_motion->x.v = tile_center(target_sprite->tile_x) << 16;
        position->y.v = target_motion->y.v = tile_center(target_sprite->tile_y) << 16;
        position->z.v = (target->creature.ground_height - 0x100) << 16;
        target_actor->height_offset.value = body->height_offset.value;
        body->action_timer = 8;
        position->velocity_z.v = ((actor->creature.ground_height << 16) - position->z.v) / body->action_timer;
        SELECT_VIEW_FRAMES(sprite, garuda_abduct_flight_frames, actor->creature.facing);
        refresh_actor_proximity_state(actor);
        refresh_actor_proximity_state(target);
        body->action_phase++;
        return;
    case GARUDA_ABDUCT_DESCEND:
        target_actor->height_offset.parts.high = body->height_offset.parts.high + 64;
        if (body->height_offset.parts.high < 0) {
            body->action_timer--;
            if (body->action_timer > 0) {
                return;
            }
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        body->height_offset.value = 0;
        target_actor->height_offset.value = 0;
        if (body->action_state_flags & GARUDA_TARGET_HOVERS) {
            target->creature.state_flags |= ACTOR_HOVERING;
        }
        if (!(body->action_state_flags & GARUDA_TARGET_NO_GRAVITY)) {
            target_actor->action_state_flags &= ~ACTION_NO_GRAVITY;
        }
        if (!(body->action_state_flags & GARUDA_TARGET_NO_LANDING)) {
            target_actor->action_state_flags &= ~ACTION_NO_LANDING;
        }
        actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        target->creature.state_flags |= ACTOR_REFRESH_GROUND;

        angle_or_duration = actor->creature.facing;
        position->velocity_z.v = 0;
        body->action_timer = 8;
        direction = FACING_DIRECTION(angle_or_duration);
        angle_or_duration = 8;
        position->velocity_x.v = -(dir_step_x[direction] << 22) / angle_or_duration;
        position->velocity_y.v = -(dir_step_y[direction] << 22) / body->action_timer;
        target_motion->velocity_z.v = 0;
        position->velocity_z.v = 0;
        body->action_phase++;
        return;
    case GARUDA_ABDUCT_RELEASE:
        body->action_timer--;
        if (body->action_timer > 0) {
            if (!(target_sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        position->x.v = tile_center(sprite->tile_x) << 16;
        final_tile_y = sprite->tile_y;
        position->velocity_x.v = position->velocity_y.v = 0;
        position->y.v = tile_center(final_tile_y) << 16;
        target_actor->action_callback.handler = body->tail.scratch.garuda.saved_handler;
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_garuda_turn;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        advance_status_timers(actor);
        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

        actor->creature.state_flags |= ACTOR_HOVERING;
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                         (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                             ? TILE_PLAYER_SIDE_COUNT_MASK
                                             : TILE_OTHER_SIDE_COUNT_MASK);
        set_tile_flags_or_count_occupant(target_sprite->tile_x, target_sprite->tile_y,
                                         (target->creature.state_flags & ACTOR_PLAYER_SIDE)
                                             ? TILE_PLAYER_SIDE_COUNT_MASK
                                             : TILE_OTHER_SIDE_COUNT_MASK);
        SELECT_VIEW_FRAMES(sprite, garuda_action_recover_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_phase++;
    /* fallthrough */
    default:
        return;
    }
}
