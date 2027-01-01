#include "dungeon/monster/nyuel.h"
#include "dungeon/actor/lifecycle.h"
#include "shared/tile_object.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "dungeon/item/state.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/item/position.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/actor/state.h"

#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/item/actor_target.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/path_choice.h"

/* Face the chosen familiar. Test whether the first familiar is adjacent even when facing the second. */
static __inline__ s16 face_familiar_and_check_first(ActorRecord *body, SpriteFrameState *sprite, ActorRecord *actor,
                                                    SpriteFrameState *goal, SpriteFrameState *first) {
    actor->creature.facing = get_rounded_facing_and_rounding_flag(
        sprite->tile_x, sprite->tile_y, goal->tile_x, goal->tile_y, &body->action_state_flags);
    return are_tiles_adjacent_no_cross_room_diagonal(
        sprite->tile_x, sprite->tile_y, first->tile_x, first->tile_y);
}

#define PULUNPA_TRY_TURN(result, base, flags, index, offset) { \
    if ((flags) & ACTION_FACING_ROUNDED_UP) { \
        (offset) = actor_turn_angle_offsets[index]; \
        (result) = (base) - (offset); \
    } else { \
        (offset) = actor_turn_angle_offsets[index]; \
        (result) = (base) + (offset); \
    } \
}

/* Pulunpa action_data.pulunpa.heading_mode selects the base heading for movement trials. */
enum PulunpaHeadingMode {
    PULUNPA_USE_FACING = 0, /* Try headings around the current facing when tracking the player or a familiar */
    PULUNPA_USE_SAVED_HEADING = 1, /* Save a random diagonal heading and restrict detours around it */
};

/*
 * Steers Pulunpa toward the nearer companion or a player-relative tile, tries clear headings, and
 * updates its path and occupancy.
 */
void choose_pulunpa_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 turn_or_height;
    s16 stop_fallback = 0;
    s16 target_x;
    s16 trial_heading;
    u16 target_y;
    u16 dungeon_flags;
    s32 actor_flags;
    s32 turn_offset;
    ActorRecord *target;

    dungeon_flags = g_dungeon_status.flags;

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor->creature.movement_queue_state >= 0) {
        if ((s8)actor->creature.movement_queue_state >= 0 ||
            try_begin_monster_front_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            update_actor_status_and_mp(actor);
        } else {
            actor->creature.action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(dungeon_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor->creature.state_flags;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            target = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
            if (target != NULL) {
                SpriteFrameState *target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, target_sprite->tile_x,
                                                         target_sprite->tile_y, &body->action_state_flags);
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
                actor->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
            }
        } else if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                                              actor->creature.facing) != NULL) {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (!(actor_flags & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            } else {
                s32 dir;
                s16 target_heading;

                dir =
                    (actor->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) &
                    DIRECTION_MASK;
                target_x = reference_tile_object.tile_x + dir_step_x[dir];
                target_y = reference_tile_object.tile_y + dir_step_y[dir];
                if (sprite->tile_x == (u16)target_x && sprite->tile_y == target_y) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                target_heading = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, target_x,
                                                                      target_y, &body->action_state_flags);
                actor->creature.facing = target_heading;
                if (check_movement_clearance_and_height(target_heading, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &body->action_state_flags);
                }
            }
        }
    } else {
        s32 room_index = sprite->room_index;
        if (room_index >= 0 && (dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else {
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                target = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                                                    actor->creature.facing);
                if (target != NULL && (target->creature.state_flags & ACTOR_PLAYER_SIDE) &&
                    get_actor_height_difference(target, actor) < PATH_STOP_DROP_LIMIT) {
                    if (check_diagonal_side_height(((actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF),
                                                   sprite->tile_x, sprite->tile_y,
                                                   actor->creature.ground_height - HEIGHT_STEP) != 0) {
                        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                }
            }
            if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                ActorRecord *first_familiar;
                ActorRecord *second_familiar;
                body->action_data.pulunpa.heading_mode = PULUNPA_USE_FACING;
                first_familiar = primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED];
                if (first_familiar == NULL ||
                    (second_familiar = primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE]) == NULL) {
                    s32 dir;
                    s32 bearing_to_actor;
                    s32 angle_sum;
                    bearing_to_actor = compute_planar_heading(
                        reference_tile_object.tile_x, reference_tile_object.tile_y, sprite->tile_x, sprite->tile_y);
                    angle_sum = ((u16)primary_actor_record->creature.facing + bearing_to_actor) & ANGLE_MASK;
                    if (angle_sum > ANGLE_QUARTER_TURN && angle_sum < 3 * ANGLE_QUARTER_TURN) {
                        actor->creature.approach_direction = 3;
                    } else if (angle_sum == ANGLE_QUARTER_TURN || angle_sum == 3 * ANGLE_QUARTER_TURN) {
                        actor->creature.approach_direction = 1;
                    } else {
                        actor->creature.approach_direction = 2;
                    }
                    dir = (actor->creature.approach_direction +
                           (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) &
                          DIRECTION_MASK;
                    target_x = reference_tile_object.tile_x + dir_step_x[dir];
                    target_y = reference_tile_object.tile_y + dir_step_y[dir];
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y, target_x, target_y, &body->action_state_flags);
                    if (sprite->tile_x == (u16)target_x && sprite->tile_y == target_y) {
                        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                } else {
                    SpriteFrameState *first_sprite = NODE_HEADER(first_familiar)->sprite;
                    SpriteFrameState *second_sprite = NODE_HEADER(second_familiar)->sprite;
                    s16 first_distance = get_tile_chebyshev_distance(first_sprite, sprite);
                    if (first_distance < get_tile_chebyshev_distance(second_sprite, sprite)) {
                        if (face_familiar_and_check_first(body, sprite, actor, first_sprite, first_sprite)) {
                            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                    } else {
                        if (face_familiar_and_check_first(body, sprite, actor, second_sprite, first_sprite)) {
                            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                    }
                }
            } else if (body->action_data.pulunpa.heading_mode == PULUNPA_USE_FACING) {
                body->action_data.pulunpa.heading_mode = PULUNPA_USE_SAVED_HEADING;
                body->action_data.pulunpa.saved_heading =
                    (generate_random_value() & 3) * ANGLE_QUARTER_TURN + ANGLE_STEP;
            }
        }
    }
    for (turn_or_height = 0; turn_or_height < DIRECTION_COUNT; turn_or_height++) {
        if (body->action_data.pulunpa.heading_mode != PULUNPA_USE_FACING) {
            s32 base_heading = body->action_data.pulunpa.saved_heading;
            PULUNPA_TRY_TURN(trial_heading, base_heading, body->action_state_flags, turn_or_height, turn_offset);
        } else {
            s32 base_heading = actor->creature.facing;
            PULUNPA_TRY_TURN(trial_heading, base_heading, body->action_state_flags, turn_or_height, turn_offset);
        }
        if (check_movement_clearance_and_height(trial_heading, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            s32 move_dir;

            if (turn_or_height >= NEAR_PLAYER_OPTIONS) {
                if ((stop_fallback != 0) || (body->action_data.pulunpa.heading_mode != PULUNPA_USE_FACING)) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
            actor->creature.facing = trial_heading;
            actor->creature.path_x[actor->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor->creature.path_y[actor->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor->creature.movement_queue_state++;
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                                  (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                      ? TILE_PLAYER_SIDE_COUNT_MASK
                                                      : TILE_OTHER_SIDE_COUNT_MASK);
            move_dir = FACING_DIRECTION(actor->creature.facing);
            sprite->tile_x += dir_step_x[move_dir];
            sprite->tile_y += dir_step_y[move_dir];
            set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                             (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                 ? TILE_PLAYER_SIDE_COUNT_MASK
                                                 : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }
        if (turn_or_height == 0 && (reference_tile_object.tile_x != sprite->tile_x ||
                                    reference_tile_object.tile_y != sprite->tile_y)) {
            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
    }

    if (turn_or_height >= DIRECTION_COUNT) {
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
    turn_or_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                   actor->creature.ground_height - HEIGHT_STEP);
    if (turn_or_height < TERRAIN_NO_FLOOR) {
        actor->creature.ground_height = turn_or_height;
    }
}
