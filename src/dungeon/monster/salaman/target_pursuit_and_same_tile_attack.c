#include "dungeon/actor/lifecycle.h"
#include "dungeon/level/room_flags.h"
#include "shared/sprite_frame_state.h"
/* Checks adjacent tiles, advances routes, and selects eligible targets. */
#include "dungeon/monster/salaman/target_pursuit_and_same_tile_attack.h"
#include "dungeon/actor.h"
#include "shared/tile_object.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/item/actor_target.h"
#include "shared/dungeon_height_query.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* check_adjacent_step_clear reports whether the route can take the next step. */
enum AdjacentStepResult {
    ADJACENT_STEP_INVALID = -1, /* The destination lies outside the grid or has no usable floor */
    ADJACENT_STEP_BLOCKED = 0, /* A side height, tile flag or protected room prevents entry */
    ADJACENT_STEP_CLEAR = 1, /* The actor can step onto the destination tile */
};

/* Checks whether a directional step is in bounds and clear of obstacles. */
s16 check_adjacent_step_clear(u32 facing, SpriteFrameState *sprite, ActorRecord *actor, u16 height_offset) {
    u16 tile_flags;
    s16 direction;
    u16 probe_x;
    u16 probe_y;
    u32 world_x;
    u32 world_y;
    MapGrid *map;
    u16 height;
    s16 room;

    direction = (facing >> DIRECTION_SHIFT) & DIRECTION_MASK;
    probe_x = sprite->tile_x + dir_step_x[direction];
    map = &g_game_work.map;
    if (probe_x == 0 || ((1 << map->shiftX) - 1) < probe_x) {
        return ADJACENT_STEP_INVALID;
    }
    probe_y = sprite->tile_y + dir_step_y[direction];
    if (probe_y == 0 || ((1 << map->shiftY) - 1) < probe_y) {
        return ADJACENT_STEP_INVALID;
    }
    world_x = tile_origin(sprite->tile_x);
    world_y = tile_origin(sprite->tile_y);
    probe_x = world_x + TILE_SIZE / 2;
    height = actor->creature.ground_height;
    probe_y = world_y + TILE_SIZE / 2;
    if (check_diagonal_side_height(direction, probe_x >> TILE_SHIFT, probe_y >> TILE_SHIFT, height - height_offset) ==
        0) {
        return ADJACENT_STEP_BLOCKED;
    }
    probe_x = direction_x_offsets[direction] + probe_x;
    probe_y = direction_y_offsets[direction] + probe_y;
    get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y, direction, &tile_flags);
    if (tile_flags & (TILE_BLOCKED | TILE_HOLY_BEAM)) {
        return ADJACENT_STEP_BLOCKED;
    }
    if (sprite->room_index < 0) {
        room = find_active_room_at_tile((sprite->tile_x + (u16)dir_step_x[direction]) & 0xFFFF,
                                        (sprite->tile_y + (u16)dir_step_y[direction]) & 0xFFFF);
        if (room >= 0 && (dungeon_rooms[room].flags & ROOM_HOLY_BEAM) &&
            !(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
            return ADJACENT_STEP_BLOCKED;
        }
    }
    if (sample_terrain_surface_height(probe_x, probe_y, height - height_offset) > TERRAIN_NO_FLOOR) {
        return ADJACENT_STEP_INVALID;
    }
    return ADJACENT_STEP_CLEAR;
}

/* Move the actor one tile toward its route target, noting the tile it leaves. When blocked it may be moved in the
 * turn order or give up the move. */
void step_actor_along_route(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                            ActorRecord *actor) {
    s16 next_heading;
    s16 scan_result;
    s32 heading;
    s32 heading_offset;
    s16 *heading_offsets;
    SpriteFrameState *reference_sprite;
    s32 direction_index;
    s8 room_index;

    if (g_dungeon_status.flags & TURN_ACTORS_DONE) {
        update_actor_status_and_mp(actor);
        return;
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        return;
    }
    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    room_index = sprite->room_index;
    if (room_index >= 0 && (dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
        select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
    } else if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
        select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
    }
    scan_result = 0;
    heading_offsets = actor_turn_angle_offsets;
    reference_sprite = &reference_tile_object;
    for (; scan_result < DIRECTION_COUNT; scan_result++) {
        heading = actor->creature.facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            heading_offset = heading_offsets[scan_result];
            next_heading = heading - heading_offset;
        } else {
            heading_offset = heading_offsets[scan_result];
            next_heading = heading + heading_offset;
        }
        if (check_adjacent_step_clear(next_heading, sprite, actor, HEIGHT_STEP) > 0) {
            actor->creature.facing = next_heading;
            actor->creature.path_x[actor->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_x;
            actor->creature.path_y[actor->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_y;
            actor->creature.movement_queue_state++;
            direction_index = FACING_DIRECTION(actor->creature.facing);
            sprite->tile_x += dir_step_x[direction_index];
            sprite->tile_y += dir_step_y[direction_index];
            break;
        }
        if (scan_result == 0 &&
            (reference_sprite->tile_x != sprite->tile_x || reference_sprite->tile_y != sprite->tile_y)) {
            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
    }

    if (scan_result >= DIRECTION_COUNT) {
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        update_actor_status_and_mp(actor);
        return;
    }
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor->creature.pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor->creature.pending_turn_updates == 0) {
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }
    scan_result = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                actor->creature.ground_height - HEIGHT_STEP);
    if (scan_result < TERRAIN_NO_FLOOR) {
        actor->creature.ground_height = scan_result;
    }
}

/* Try a same-tile attack. Return -1 to defer, 0 if out of height range, or consume a pending turn update and return
 * 1 when the attack starts. */
s32 try_attack_target_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                           ActorRecord *actor_ptr) {
    s32 attack_distance;
    ActorRecord *target_actor;
    ActorRecord *object;
    ActorRecord *actor;
    SpriteFrameState *actor_sprite;
    u16 global_flags;

    object = body;
    actor = actor_ptr;
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        actor_sprite = sprite;

        actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
        actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        target_actor = find_eligible_entry_at_coordinates(actor, actor_sprite->tile_x, actor_sprite->tile_y);
        actor->creature.property_flags &= ~ACTOR_BASE_PLAYER_SIDE;
        actor->creature.state_flags &= ~ACTOR_PLAYER_SIDE;
        global_flags = g_dungeon_status.flags;
        if (!(global_flags & TURN_ACTORS_CHOOSE)) {
            goto check_flag_8;
        }
    }
fail:
    return MONSTER_ATTACK_DEFERRED;
check_flag_8:
    if (global_flags & TURN_PLAYER_STEP) {
        goto fail;
    }

    if ((u16)(-get_actor_height_difference(target_actor, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        goto fail;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        goto fail;
    }

    object->action_phase = ACTOR_ATTACK_STEP_ON;
    object->action_callback.handler = NULL;
    object->action_id = ACTOR_STATE_ATTACK;
    actor->creature.accuracy = ACCURACY_FULL;
    attack_distance = ATTACK_OWN_TILE;
    actor->creature.attack_bonus = 0;
    actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
    actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
    prepare_directional_attack(actor, actor_sprite, actor->creature.facing, attack_distance, NULL);
    actor->creature.property_flags &= ~ACTOR_BASE_PLAYER_SIDE;
    actor->creature.state_flags &= ~ACTOR_PLAYER_SIDE;
    actor->creature.pending_turn_updates--;
    return MONSTER_ATTACK_STARTED;
}

/* Picks a target as the player side would, tries to attack it if it is on the actor's own tile, else faces it, then
 * steps along the route. */
s32 choose_target_and_attack_or_step(ActorRecord *actor_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor;
    SpriteFrameState *target;
    ActorRecord *found_entry;
    ActorRecord *target_entry;

    actor = actor_arg;
    actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
    actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
    actor->creature.target = choose_nearest_target_actor(sprite, actor, 4);

    actor->creature.property_flags &= ~ACTOR_BASE_PLAYER_SIDE;
    target_entry = actor->creature.target;
    actor->creature.state_flags &= ~ACTOR_PLAYER_SIDE;
    if (target_entry != NULL) {
        target = NODE_HEADER(target_entry)->sprite;
        actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
        actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        found_entry = find_eligible_entry_at_coordinates(
            actor,
            sprite->tile_x,
            sprite->tile_y);
        actor->creature.property_flags &= ~ACTOR_BASE_PLAYER_SIDE;
        actor->creature.state_flags &= ~ACTOR_PLAYER_SIDE;
        if (found_entry == actor->creature.target) {
            try_attack_target_tile(actor, position, sprite, actor);
            return 0;
        }
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x,
            sprite->tile_y,
            target->tile_x,
            target->tile_y,
            &actor->action_state_flags);
        actor->creature.action_flags |= ACTOR_ACTION_PENDING;
    }

    step_actor_along_route(actor_arg, position, sprite, actor);
    return 0;
}
