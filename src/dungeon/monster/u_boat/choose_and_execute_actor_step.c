#include "shared/entity.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/dir_step.h"
#include "shared/object_node.h"
#include "dungeon/monster/u_boat.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/item/state.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"


#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/actor_target.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"



/* Chooses U-Boat's move: orders an attack, stays put or takes the next clear step, recording its path and updating
 * tile occupancy unless STATUS_NO_TILE_OCCUPANCY is on. */
void choose_and_execute_actor_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 near_target;
    s32 attempt;
    s32 target_nearby = 0;
    u32 state_flags;
    u32 actor_flags;
    s32 direction_offset;
    s32 base_angle;
    s16 move_angle;
    short *x_step;
    s16 no_occupancy;
    ActorRecord *found_target;
    SpriteFrameState *object;

    state_flags = g_dungeon_status.flags;
    near_target = 0;

    if ((state_flags & TURN_ACTORS_DONE) || ((s8)actor->creature.movement_queue_state >= 0)) {
        if ((actor->creature.ai_mode >= FAMILIAR_SUPPORTS) || body->tail.scratch.u_boat.submerged ||
            (try_u_boat_attack_or_surface(body, position, sprite, actor) == 0)) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (g_dungeon_status.active_actor != actor) {
            return;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        return;
    }
    if (!(state_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor->creature.state_flags;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            found_target = find_adjacent_actor(actor, sprite->tile_x,
                sprite->tile_y);
            if (found_target != NULL) {
                object = NODE_HEADER(found_target)->sprite;
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    object->tile_x, object->tile_y, &body->action_state_flags);
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            if (!(actor->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
                actor->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.facing += (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing) != NULL) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s32 direction;
                u16 target_x;
                u16 target_y;
                s16 new_angle;
                SpriteFrameState *target;

                target = &reference_tile_object;
                direction = (actor->creature.approach_direction +
                             (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK;
                target_x = target->tile_x +
                           dir_step_x[direction];
                target_y = target->tile_y +
                           dir_step_y[direction];
                if ((sprite->tile_x == target_x) &&
                    (sprite->tile_y == target_y)) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                new_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y,
                                          target_x, target_y, &body->action_state_flags);
                actor->creature.facing = new_angle;
                if (check_directional_move_and_terrain(new_angle, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &body->action_state_flags);
                }

                if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    near_target = 1;
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
        }
    } else {
        if (sprite->room_index >= 0 && (dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            found_target = probe_directional_neighbor(actor, sprite->tile_x,
                sprite->tile_y,
                                  actor->creature.facing);
            if ((found_target != NULL) && (found_target->creature.state_flags & ACTOR_PLAYER_SIDE) &&
                (get_actor_height_difference(found_target, actor) < 0x81) &&
                (check_diagonal_side_height((actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                    actor->creature.ground_height - HEIGHT_STEP) != 0)) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                SpriteFrameState *target = &reference_tile_object;
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    target->tile_x, target->tile_y, &body->action_state_flags);
                if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y, target->tile_x,
                    target->tile_y) != 0) {
                    if (get_actor_height_difference(primary_actor_record, actor) < 0x81) {
                        if (check_diagonal_side_height((actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF, sprite->tile_x,
                            sprite->tile_y,
                                actor->creature.ground_height - HEIGHT_STEP) != 0) {
                            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                    }
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
        }
    }

    for (attempt = 0; attempt < DIRECTION_COUNT; attempt++) {
        base_angle = actor->creature.facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            s32 angle_delta = actor_turn_angle_offsets[attempt];

            move_angle = base_angle - angle_delta;
        } else {
            s32 angle_delta = actor_turn_angle_offsets[attempt];

            move_angle = base_angle + angle_delta;
        }
        if (check_directional_move_and_terrain(move_angle, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            if (attempt >= 3) {
                target_nearby = near_target;

                if (target_nearby) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
            actor->creature.facing = move_angle;
            actor->creature.path_x[actor->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor->creature.path_y[actor->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor->creature.movement_queue_state++;
            no_occupancy = get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY);
            if (no_occupancy == 0) {
                update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                    (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            }
            direction_offset = FACING_DIRECTION(actor->creature.facing);
            x_step = dir_step_x;
            x_step += direction_offset;
            sprite->tile_x += *x_step;
            sprite->tile_y += dir_step_y[direction_offset];
            if (no_occupancy == 0) {
                set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                    (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            }
            break;
        }
        if (attempt == 0) {
            if ((reference_tile_object.tile_x != sprite->tile_x || reference_tile_object.tile_y != sprite->tile_y)
                &&
                (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0)) {
                return;
            }
        }
    }
    if (attempt >= DIRECTION_COUNT) {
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
    attempt = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                      actor->creature.ground_height - HEIGHT_STEP);
    if (attempt < TERRAIN_NO_FLOOR) {
        actor->creature.ground_height = attempt;
    }
}
