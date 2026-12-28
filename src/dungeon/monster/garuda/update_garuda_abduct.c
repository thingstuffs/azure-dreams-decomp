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

/* Garuda lifts the actor ahead and flies off with it. Both come down on a random tile and the one beside it, in
 * another room if the floor has one. After 63 failed tries the actor is put back on its old tile. */
void update_garuda_abduct(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    ObjectPosition *target_motion;
    s16 saved_x;
    s16 saved_y;
    s16 launch_ticks;
    s32 tile_type;
    s16 landing_height;
    s32 direction;
    s16 tile_blocked;
    s32 reverse_angle;
    s32 attempts;
    s16 target_height;
    u32 state;
    u32 target_flags;
    s32 launch_duration;
    u32 final_y;
    u32 height_adjust;
    SpriteFrameState *target_sprite;
    ActorRecord *target;
    ActorRecord *target_actor;
    s16 angle_or_duration;

    target = actor->tail.scratch.garuda.target;
    state = actor->action_phase;
    target_actor = target;
    target_motion = NODE_HEADER(target)->position;
    target_sprite = NODE_HEADER(target)->sprite;
    switch (state) {
    case GARUDA_ABDUCT_BEGIN:
        actor->tail.scratch.garuda.saved_handler = target_actor->action_callback.handler;
        if (target->creature.state_flags & ACTOR_HOVERING) {
            actor->action_state_flags |= GARUDA_TARGET_HOVERS;
        } else {
            actor->action_state_flags &= ~GARUDA_TARGET_HOVERS;
        }
        if (target_actor->action_state_flags & ACTION_NO_GRAVITY) {
            actor->action_state_flags |= GARUDA_TARGET_NO_GRAVITY;
        } else {
            actor->action_state_flags &= ~GARUDA_TARGET_NO_GRAVITY;
        }
        if (target_actor->action_state_flags & ACTION_NO_LANDING) {
            actor->action_state_flags |= GARUDA_TARGET_NO_LANDING;
            target_actor->action_callback.handler = 0;
            target_flags = target->creature.state_flags;
            target_sprite = NODE_HEADER(target)->sprite;
        } else {
            actor->action_state_flags &= ~GARUDA_TARGET_NO_LANDING;
            target_actor->action_callback.handler = 0;
            target_flags = target->creature.state_flags;
            target_sprite = NODE_HEADER(target)->sprite;
        }
        update_map_cell_flags_with_item_limit(target_sprite->tile_x, target_sprite->tile_y,
            (target_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
            (entity->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        entity->creature.state_flags &= ~ACTOR_HOVERING;
        direction = FACING_DIRECTION(entity->creature.facing);
        actor->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            actor->action_timer = 0xC;
        } else if (!(target_sprite->flags & SPRITE_OFFSCREEN)) {
            actor->action_timer = 0xC;
        } else {
            actor->action_timer = 0;
            actor->action_phase = GARUDA_ABDUCT_CARRY_OFF;
            return;
        }
        launch_duration = 0xC;
        motion->velocity_x.v = (dir_step_x[direction] << 0x16) / launch_duration;
        motion->velocity_y.v = (dir_step_y[direction] << 0x16) / actor->action_timer;
        motion->velocity_z.v = 0;
        target->creature.state_flags &= ~ACTOR_HOVERING;
        target_actor->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        SELECT_VIEW_FRAMES(sprite, garuda_abduct_launch_frames, entity->creature.facing);
        actor->action_phase++;
    /* fallthrough */
    case GARUDA_ABDUCT_APPROACH:
        launch_ticks = --actor->action_timer;
        if (launch_ticks == 8) {
            motion->velocity_z.v =
                ((target_motion->z.w.i - entity->creature.ground_height - entity_height_offsets[target->creature.species] + 0x10) << 16) / launch_ticks;
            target_actor->height_offset.parts.high = target_actor->height_offset.parts.high + target->creature.ground_height;
            target->creature.ground_height = 0;
        }
        if (actor->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->velocity_z.v = WORLD_UNITS(-4);
        play_sound_if_enabled(0x802);
        actor->action_timer = 0x10;
        SELECT_VIEW_FRAMES(sprite, garuda_abduct_flight_frames, entity->creature.facing);
        actor->action_phase++;
        return;
    case GARUDA_ABDUCT_CARRY_OFF:
        motion->velocity_z.v += WORLD_UNITS(-2);
        height_adjust = entity_height_offsets[target->creature.species];
        target_actor->height_offset.parts.high = (motion->z.w.i + height_adjust) - 0x10;
        actor->action_timer--;
        if (actor->action_timer > 0) {
            if (!(target_sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        saved_x = target_sprite->tile_x;
        attempts = 0x40;
        reverse_angle = entity->creature.facing;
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
            tile_type = select_dungeon_spawn_tile(&target_sprite->tile_x, &target_sprite->tile_y);
            if (tile_type < 0) {
                continue;
            }
            if (tile_type == reference_tile_object.room_index && dungeon_room_count >= 2) {
                continue;
            }
            tile_blocked = is_neighbor_tile_blocked(target_sprite->tile_x, target_sprite->tile_y, direction);
            if (tile_blocked != 0) {
                continue;
            }
            target_sprite->room_index = tile_type;
            sprite->room_index = tile_type;
            sprite->tile_x = target_sprite->tile_x + dir_step_x[direction];
            sprite->tile_y = target_sprite->tile_y + dir_step_y[direction];
            landing_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                motion->z.w.i - 0x80);
            entity->creature.ground_height = landing_height;
            if (landing_height > TERRAIN_NO_FLOOR) {
                continue;
            }
            target_height = sample_terrain_surface_height(tile_center(target_sprite->tile_x),
                tile_center(target_sprite->tile_y),
                motion->z.w.i - 0x80);
            target->creature.ground_height = target_height;
            if (target_height > TERRAIN_NO_FLOOR) {
                continue;
            }
            if (entity->creature.ground_height == target_height) {
                break;
            }
        }
place_actors:
        motion->x.v = target_motion->x.v = tile_center(target_sprite->tile_x) << 16;
        motion->y.v = target_motion->y.v = tile_center(target_sprite->tile_y) << 16;
        motion->z.v = (target->creature.ground_height - 0x100) << 0x10;
        target_actor->height_offset.value = actor->height_offset.value;
        actor->action_timer = 8;
        motion->velocity_z.v = ((entity->creature.ground_height << 0x10)
            - motion->z.v) / actor->action_timer;
        SELECT_VIEW_FRAMES(sprite, garuda_abduct_flight_frames, entity->creature.facing);
        refresh_actor_proximity_state(entity);
        refresh_actor_proximity_state(target);
        actor->action_phase++;
        return;
    case GARUDA_ABDUCT_DESCEND:
        target_actor->height_offset.parts.high = actor->height_offset.parts.high + 0x40;
        if (actor->height_offset.parts.high < 0) {
            actor->action_timer--;
            if (actor->action_timer > 0) {
                return;
            }
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        actor->height_offset.value = 0;
        target_actor->height_offset.value = 0;
        if (actor->action_state_flags & GARUDA_TARGET_HOVERS) {
            target->creature.state_flags |= ACTOR_HOVERING;
        }
        if (!(actor->action_state_flags & GARUDA_TARGET_NO_GRAVITY)) {
            target_actor->action_state_flags &= ~ACTION_NO_GRAVITY;
        }
        if (!(actor->action_state_flags & GARUDA_TARGET_NO_LANDING)) {
            target_actor->action_state_flags &= ~ACTION_NO_LANDING;
        }
        entity->creature.state_flags |= ACTOR_REFRESH_GROUND;
        target->creature.state_flags |= ACTOR_REFRESH_GROUND;

        angle_or_duration = entity->creature.facing;
        motion->velocity_z.v = 0;
        actor->action_timer = 8;
        direction = FACING_DIRECTION(angle_or_duration);
        angle_or_duration = 8;
        motion->velocity_x.v = -(dir_step_x[direction] << 0x16) / angle_or_duration;
        motion->velocity_y.v = -(dir_step_y[direction] << 0x16) / actor->action_timer;
        target_motion->velocity_z.v = 0;
        motion->velocity_z.v = 0;
        actor->action_phase++;
        return;
    case GARUDA_ABDUCT_RELEASE:
        actor->action_timer--;
        if (actor->action_timer > 0) {
            if (!(target_sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        motion->x.v = tile_center(sprite->tile_x) << 16;
        final_y = sprite->tile_y;
        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->y.v = tile_center(final_y) << 16;
        target_actor->action_callback.handler = actor->tail.scratch.garuda.saved_handler;
        spend_actor_mp(entity, MP_POINTS(1));
        actor->action_callback.handler = dispatch_garuda_actions;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        advance_status_timers(entity);
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

        entity->creature.state_flags |= ACTOR_HOVERING;
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, (entity->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        set_tile_flags_or_count_occupant(target_sprite->tile_x, target_sprite->tile_y,
            (target->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        SELECT_VIEW_FRAMES(sprite, garuda_action_recover_direction_frames, entity->creature.facing);
        entity->creature.pending_turn_updates = 0;
        entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->action_phase++;
    /* fallthrough */
    default:
        return;
    }
}
