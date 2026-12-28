#include "dungeon/actor/lifecycle.h"
#include "dungeon/level/room_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/monster/tyrant/choose_tyrant_move_direction.h"
#include "dungeon/level/tile.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state.h"

/* Updates actor movement, choosing a direction and recording its path. */
/* Chooses Tyrant's next clear step, with a flagged nearby-target shortcut, then records the path and
 * updates tile occupancy. */
void choose_tyrant_move_direction(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 limit_turn;
    s16 step_index;
    s16 *angle_steps;
    DungeonGlobalStatus *state;
    ActorRecord *target_link;
    u16 state_flags;
    s32 actor_flags;
    s32 current_angle;
    s32 turn_limit;
    s32 trial_angle;
    s32 turn_flags;
    SpriteFrameState *target_sprite;

    state = &g_dungeon_status;
    state_flags = state->flags;
    limit_turn = 0;

    if ((state_flags & TURN_ACTORS_DONE) || (s8)actor->creature.movement_queue_state >= 0) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_begin_tyrant_attack(body, position, sprite, actor) == 0) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (state->active_actor == actor) {
            actor->creature.action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }

    if (!(state_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor->creature.state_flags;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            target_link = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
            if (target_link != 0) {
                target_sprite = NODE_HEADER(target_link)->sprite;

                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    target_sprite->tile_x, target_sprite->tile_y, &body->action_state_flags);
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            turn_flags = actor->creature.property_flags;

            if (!(turn_flags & ACTOR_CONFUSION_ROLLED)) {
                actor->creature.property_flags = turn_flags | ACTOR_CONFUSION_ROLLED;
                turn_limit = generate_random_value();
                current_angle = (u16)actor->creature.facing + ((turn_limit & 7) << 9);
                actor->creature.facing = current_angle;
            }
        } else {
            if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                              actor->creature.facing) != 0) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
        } else if (!(actor_flags & ACTOR_PLAYER_AWARE)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else {
            u16 *angle_work;
            s16 next_angle;
            s32 direction;
            s32 target_x;
            s32 target_y;

            direction = (actor->creature.approach_direction +
                         (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK;
            target_x = reference_tile_object.tile_x + (u16)dir_step_x[direction];
            target_y = reference_tile_object.tile_y + (u16)dir_step_y[direction];
            if ((sprite->tile_x == (u16)target_x) &&
                (sprite->tile_y == (u16)target_y)) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            angle_work = &body->action_state_flags;
            next_angle = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                target_x, target_y, angle_work);

            actor->creature.facing = next_angle;
            if (check_movement_clearance_and_height(next_angle, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, angle_work);
            }
            if (are_tiles_adjacent_no_cross_room_diagonal(
                     sprite->tile_x, sprite->tile_y,
                     reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                limit_turn = 1;
            }
        }
    } else {
        if (sprite->room_index >= 0 && (dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else
            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
            } else {
                target_link = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
                if (!(body->action_state_flags & TYRANT_WILD)) {
                } else if (target_link == 0) {
                } else if (check_diagonal_side_height(
                         ((actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF),
                         sprite->tile_x, sprite->tile_y,
                         actor->creature.ground_height - HEIGHT_STEP) != 0) {
                    target_sprite = NODE_HEADER(target_link)->sprite;

                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        target_sprite->tile_x, target_sprite->tile_y, &body->action_state_flags);
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                } else {
                    if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                                      actor->creature.facing) != 0) {
                        if (check_diagonal_side_height(
                                 ((actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF),
                                 sprite->tile_x, sprite->tile_y,
                                 actor->creature.ground_height - HEIGHT_STEP) != 0) {
                            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                    }
                    if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
                        select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
                    } else {
                        SpriteFrameState *goal = &reference_tile_object;
                        u16 *angle_work = &body->action_state_flags;

                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y,
                            goal->tile_x, goal->tile_y, angle_work);
                        if (are_tiles_adjacent_no_cross_room_diagonal(
                                 sprite->tile_x, sprite->tile_y,
                                 goal->tile_x, goal->tile_y) != 0) {
                            if (check_diagonal_side_height(
                                     ((actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF),
                                     sprite->tile_x, sprite->tile_y,
                                     actor->creature.ground_height - HEIGHT_STEP) != 0) {
                                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                                return;
                            }
                        }
                    }
                }
            }
    }

    step_index = 0;
    angle_steps = actor_turn_angle_offsets;

    for (; step_index < DIRECTION_COUNT; step_index++) {
        current_angle = actor->creature.facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            trial_angle = current_angle - angle_steps[step_index];
        } else {
            trial_angle = current_angle + angle_steps[step_index];
        }
        if (check_movement_clearance_and_height(trial_angle, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            s32 move_offset;
            short *step;

            if (step_index >= 3) {
                turn_limit = limit_turn;
                if (turn_limit != 0) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
            actor->creature.facing = trial_angle;
            actor->creature.path_x[actor->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_x;
            actor->creature.path_y[actor->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_y;
            actor->creature.movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                sprite->tile_x, sprite->tile_y,
                (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

            move_offset = FACING_DIRECTION(actor->creature.facing);
            step = dir_step_x;

            step += move_offset;
            sprite->tile_x += *step;
            sprite->tile_y += dir_step_y[move_offset];
            set_tile_flags_or_count_occupant(
                sprite->tile_x, sprite->tile_y,
                (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }

        if ((step_index == 0) &&
            (reference_tile_object.tile_x != sprite->tile_x || reference_tile_object.tile_y != sprite->tile_y) &&
            (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0)) {
            return;
        }
    }

    if (step_index >= DIRECTION_COUNT) {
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

    step_index = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
        actor->creature.ground_height - HEIGHT_STEP);
    if (step_index < TERRAIN_NO_FLOOR) {
        actor->creature.ground_height = step_index;
    }
}
