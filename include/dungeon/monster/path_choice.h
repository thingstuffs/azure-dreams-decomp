#ifndef DUNGEON_MONSTER_PATH_CHOICE_H
#define DUNGEON_MONSTER_PATH_CHOICE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_height_query.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/direction.h"
#include "shared/dir_step.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/actor/lifecycle.h"
#include "dungeon/actor/state.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/random.h"

/* With the path closed, a monster can attack, spend the turn or wait. Confusion, formation, Holy Beam, the player
 * or the route can set the heading. Unless confused, a blind monster starts from its old heading and stops for a
 * targetable actor one tile ahead whose ground height differs by less than 64 units. Each pass tries up to eight
 * directions and can queue one departure tile and move the sprite to the destination. Each member's heading names
 * only its monster's special traits. The turn controller revisits open paths with updates left. The body holds the
 * route room and rounding flag. The actor holds the facing, route target, queued tiles and remaining updates. */
enum {
    /* An actor in formation beside the player goes straight on or 45 degrees to either side.
     * If the first free heading comes later in the list, the choice is closed. */
    NEAR_PLAYER_OPTIONS = 3,
    MAX_NEIGHBOR_DROP = 4 * HEIGHT_STEP
};

/* PATH_CHOICE_OPEN is the sign bit. The low bits count the queued tiles. */
static __inline__ s32 path_choice_closed(ActorRecord *actor) {
    s8 queue_state = actor->creature.movement_queue_state;

    return queue_state >= 0;
}

/* Close the choice without discarding tiles already queued this turn. */
static __inline__ void close_path_choice(ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
}

static __inline__ void order_attack_if_active(ActorRecord *actor) {
    if (g_dungeon_status.active_actor == actor) {
        actor->creature.action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC |
                                       TURN_ACTION_ATTACK;
    }
}

static __inline__ s32 action_pending(ActorRecord *actor) {
    return actor->creature.action_flags & ACTOR_ACTION_PENDING;
}

/* Losing track of the player can invalidate the saved route. */
static __inline__ u32 refresh_player_awareness(ActorRecord *body, SpriteFrameState *sprite,
                                               ActorRecord *actor, s32 notice, s32 forget) {
    update_actor_proximity_flag(sprite, actor, notice, forget, &body->route_room);
    return actor->creature.state_flags;
}

static __inline__ ActorRecord *actor_ahead(ActorRecord *actor, SpriteFrameState *sprite) {
    return probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
}

static __inline__ ActorRecord *adjacent_actor(ActorRecord *actor, SpriteFrameState *sprite) {
    return find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
}

/* Across a room boundary only an orthogonal neighbor counts. */
static __inline__ s16 beside_player(const SpriteFrameState *sprite) {
    return are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                                                     reference_tile_object.tile_x, reference_tile_object.tile_y);
}

/* Only a diagonal step needs the heights of the two side tiles. */
static __inline__ s16 side_heights_clear(ActorRecord *actor, SpriteFrameState *sprite) {
    return check_diagonal_side_height(actor->creature.facing >> DIRECTION_SHIFT,
                                      sprite->tile_x, sprite->tile_y, actor->creature.ground_height - HEIGHT_STEP);
}

/* Heights increase downwards, so the signed difference limits only the drop. */
static __inline__ s32 within_drop_limit(ActorRecord *target, ActorRecord *actor) {
    return get_actor_height_difference(target, actor) <= MAX_NEIGHBOR_DROP;
}

/* Rounding toward a tile also sets the order of the detours. */
static __inline__ s32 heading_to_tile(ActorRecord *body, SpriteFrameState *sprite, s16 x, s16 y) {
    return get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, x, y,
                                                &body->action_state_flags);
}

static __inline__ void face_sprite_and_stop(ActorRecord *body, SpriteFrameState *sprite,
                                            ActorRecord *actor, SpriteFrameState *target_sprite) {
    actor->creature.facing = heading_to_tile(body, sprite, target_sprite->tile_x, target_sprite->tile_y);
    close_path_choice(actor);
}

static __inline__ void face_neighbor_and_stop(ActorRecord *body, SpriteFrameState *sprite,
                                              ActorRecord *actor, ActorRecord *neighbor) {
    face_sprite_and_stop(body, sprite, actor, NODE_HEADER(neighbor)->sprite);
}

/* Turn by a random number of eighths, at most once per turn. */
static __inline__ void roll_confused_turn(ActorRecord *actor) {
    if (!(actor->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
        actor->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
        actor->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
    }
}

static __inline__ void face_player(ActorRecord *body, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    actor->creature.facing = heading_to_tile(body, sprite,
                                             reference_tile_object.tile_x, reference_tile_object.tile_y);
}

static __inline__ void choose_route_heading(ActorRecord *body, SpriteFrameState *sprite,
                                            ActorRecord *actor) {
    select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
}

static __inline__ s32 has_holy_beam(s32 room) {
    return dungeon_rooms[room].flags & ROOM_HOLY_BEAM;
}

/* The formation tile rotates with the player's facing. */
static __inline__ s32 formation_direction(ActorRecord *actor) {
    return (actor->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) &
           DIRECTION_MASK;
}

static __inline__ s16 step_clearance(s16 angle, SpriteFrameState *sprite, ActorRecord *actor) {
    return check_movement_clearance_and_height(angle, sprite, actor, HEIGHT_STEP);
}

/* This test lets the monster enter hover-only tiles. step_clearance refuses them. */
static __inline__ s16 hover_step_clearance(s16 angle, SpriteFrameState *sprite,
                                           ActorRecord *actor) {
    return check_directional_move_and_terrain(angle, sprite, actor, HEIGHT_STEP);
}

/* Fall back to the player if the approach is blocked. Return whether
 * the actor is already beside the player and should avoid wide detours. */
static __inline__ s16 approach_formation(ActorRecord *body, SpriteFrameState *sprite,
                                         ActorRecord *actor, s16 x, s16 y) {
    actor->creature.facing = heading_to_tile(body, sprite, x, y);
    if (step_clearance(actor->creature.facing, sprite, actor) <= MOVE_BLOCKED) {
        face_player(body, sprite, actor);
    }
    return beside_player(sprite);
}

/* The same approach for a monster that can enter hover-only tiles. */
static __inline__ s16 approach_formation_hovering(ActorRecord *body, SpriteFrameState *sprite,
                                                  ActorRecord *actor, s16 x, s16 y) {
    actor->creature.facing = heading_to_tile(body, sprite, x, y);
    if (hover_step_clearance(actor->creature.facing, sprite, actor) <= MOVE_BLOCKED) {
        face_player(body, sprite, actor);
    }
    return beside_player(sprite);
}

/* Reads one offset with its sign. With the table in the angle expression itself the loads are unsigned. */
static __inline__ s32 heading_offset(s32 turn_index) {
    return actor_turn_angle_offsets[turn_index];
}

/* The true direction lies below a heading that was rounded up, so detours start on that side. */
static __inline__ s32 rounded_up(ActorRecord *body) {
    return body->action_state_flags & ACTION_FACING_ROUNDED_UP;
}

static __inline__ s32 off_player_tile(SpriteFrameState *sprite) {
    return reference_tile_object.tile_x != sprite->tile_x ||
           reference_tile_object.tile_y != sprite->tile_y;
}

/* Move the actor to the end of the turn order, at most once per turn. Return true if it moved. */
static __inline__ s16 try_defer_path_choice(ActorRecord *actor) {
    return move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header));
}

static __inline__ u16 occupancy_mask(ActorRecord *actor) {
    return (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
               ? TILE_PLAYER_SIDE_COUNT_MASK
               : TILE_OTHER_SIDE_COUNT_MASK;
}

/* Save the tile we leave so rotate_actor_movement_queue can restore the start. */
static __inline__ void record_departure(ActorRecord *actor, SpriteFrameState *sprite, s16 angle) {
    actor->creature.facing = angle;
    actor->creature.path_x[actor->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_x;
    actor->creature.path_y[actor->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_y;
    actor->creature.movement_queue_state++;
}

static __inline__ void release_path_tile(ActorRecord *actor, s32 x, s32 y) {
    update_map_cell_flags_with_item_limit(x, y, occupancy_mask(actor));
}

static __inline__ void advance_path_tile(ActorRecord *actor, SpriteFrameState *sprite) {
    s32 direction = FACING_DIRECTION(actor->creature.facing);

    sprite->tile_x += dir_step_x[direction];
    sprite->tile_y += dir_step_y[direction];
}

static __inline__ void reserve_path_tile(ActorRecord *actor, s16 x, s16 y) {
    set_tile_flags_or_count_occupant(x, y, occupancy_mask(actor));
}

/* Reserve the destination while the rest of the turn is still being planned. */
static __inline__ void queue_step(ActorRecord *actor, SpriteFrameState *sprite, s16 angle) {
    record_departure(actor, sprite, angle);
    release_path_tile(actor, sprite->tile_x, sprite->tile_y);
    advance_path_tile(actor, sprite);
    reserve_path_tile(actor, sprite->tile_x, sprite->tile_y);
}

static __inline__ void finish_blocked_path(ActorRecord *actor) {
    close_path_choice(actor);
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    update_actor_status_and_mp(actor);
}

/* Take one update off the turn for the queued step, count the movement and
 * keep the room of the last look-up for the route: the step does not renew it.
 * Return the number of updates left. */
static __inline__ s32 spend_path_step(ActorRecord *body, SpriteFrameState *sprite,
                                      ActorRecord *actor) {
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor->creature.pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count++;
    return actor->creature.pending_turn_updates;
}

/* A missing floor leaves the last usable height in place. */
static __inline__ void update_path_height(ActorRecord *actor, s16 ground_height) {
    if (ground_height < TERRAIN_NO_FLOOR) {
        actor->creature.ground_height = ground_height;
    }
}

/* The signed height difference must be below this limit to stop beside a target. */
#define PATH_STOP_DROP_LIMIT 129 /* Allow a drop of up to four height steps when stopping next to a target */

#endif
