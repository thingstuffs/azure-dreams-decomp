#include "common.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "shared/actor_status.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"




struct ActorRecord; 
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/item/state.h"
#include "dungeon/level.h"

extern s16 check_movement_clearance_and_height(s16, void *, void *, s16);
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/actor/state.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"



/* Select a movement direction, record the previous tile, and update the actor position and height. */
/* Chooses Beldo's next clear step from actor or player-relative targets, records the path, and updates
 * tile occupancy and height. */
void advance_actor_movement_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 near_target;
    u8 target_nearby = 0;
    s16 height_result;
    s32 attempt;
    short *x_offsets;
    DungeonGlobalStatus *dungeon_state;
    DungeonGlobalStatus *turn_state;
    u32 dungeon_flags;
    u32 actor_flags;
    s32 path_result;
    s32 random_bits;
    s32 direction_offset;
    s32 moved;
    s32 tile_mask;
    s32 base_angle;
    s16 move_angle;
    u8 next_x;
    s32 next_y;
    ActorRecord *found;
    SpriteFrameState *object;

    dungeon_state = &g_dungeon_status;
    dungeon_flags = dungeon_state->flags;
    near_target = 0;

    if ((dungeon_flags & TURN_ACTORS_DONE) || ((s8)actor->movement_queue_state >= 0)) {
        if ((actor->ai_mode >= 2) ||
            (try_actor_attack(body, position, sprite, actor) == 0)) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (dungeon_state->active_actor != actor) {
            return;
        }
        actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        return;
    }
    if (!(dungeon_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            s32 object_status;

            found = find_adjacent_actor(actor, sprite->tile_x,
                sprite->tile_y);
            if (found != NULL) {
                object = NODE_HEADER(found)->sprite;
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    object->tile_x, object->tile_y, &body->action_state_flags);
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            object_status = actor->flags14;
            if (!(object_status & ACTOR_CONFUSION_ROLLED)) {
                object_status |= ACTOR_CONFUSION_ROLLED;
                actor->flags14 = object_status;
                random_bits = generate_random_value();
                actor->facing += (random_bits & 7) << 9;
            }
        } else {
            found = probe_directional_neighbor(actor, sprite->tile_x,
                sprite->tile_y,
                                  actor->facing);
            if (found != NULL) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (body->tail.scratch.beldo_large.script_active) {
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s32 direction;
                u16 target_x;
                s32 target_y;
                s16 new_angle;
                SpriteFrameState *target;

                target = &reference_tile_object;
                direction = (actor->approach_direction +
                             (primary_actor_record->facing >> 9)) & 7;
                target_x = target->tile_x +
                           dir_step_x[direction];
                target_y = target->tile_y +
                           (u16)dir_step_y[direction];
                if ((sprite->tile_x == target_x) &&
                    (sprite->tile_y == (u16)target_y)) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                new_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y,
                                          target_x, target_y, &body->action_state_flags);
                actor->facing = new_angle;
                if (check_movement_clearance_and_height(new_angle, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    SpriteFrameState *retry_target = &reference_tile_object;

                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        retry_target->tile_x, retry_target->tile_y,
                        &body->action_state_flags);
                }

                if (test_neighbor_position_relation(sprite->tile_x,
                    sprite->tile_y,
                                   reference_tile_object.tile_x,
                                   reference_tile_object.tile_y) != 0) {
                    near_target = 1;
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
        }
    } else {
        s32 kind;

        kind = sprite->room_index;
        if ((kind >= 0) && (dungeon_rooms[kind].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            found = probe_directional_neighbor(actor, sprite->tile_x,
                sprite->tile_y,
                                  actor->facing);
            if ((found != NULL) && (found->flags1C & ACTOR_PLAYER_SIDE) &&
                (get_actor_height_difference(found, actor) < 0x81) &&
                (check_diagonal_side_height((actor->facing >> 9) & 0xFFFF,
                                sprite->tile_x, sprite->tile_y,
                                actor->ground_height - HEIGHT_STEP) != 0)) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (actor->flags1C & ACTOR_PLAYER_AWARE) {
                SpriteFrameState *target = &reference_tile_object;
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    target->tile_x, target->tile_y, &body->action_state_flags);
                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                                   target->tile_x, target->tile_y) != 0) {
                    if (get_actor_height_difference(primary_actor_record, actor) < 0x81) {
                        path_result = check_diagonal_side_height(
                            (actor->facing >> 9) & 0xFFFF,
                            sprite->tile_x, sprite->tile_y,
                            actor->ground_height - HEIGHT_STEP);
                        if (path_result != 0) {
                            actor->movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                    }
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
        }
    }
    attempt = 0;
    x_offsets = dir_step_x;

    while (attempt < 8) {
        base_angle = actor->facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            s32 angle_delta = actor_turn_angle_offsets[attempt];

            move_angle = base_angle - angle_delta;
        } else {
            s32 angle_delta = actor_turn_angle_offsets[attempt];

            move_angle = base_angle + angle_delta;
        }
        if (check_movement_clearance_and_height(move_angle, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            if (attempt >= 3) {
                target_nearby = near_target;

                if (target_nearby) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
            actor->facing = move_angle;
            actor->path_x[actor->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor->path_y[actor->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor->movement_queue_state++;
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                          (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            direction_offset = FACING_DIRECTION(actor->facing);
            sprite->tile_x += x_offsets[direction_offset];
            sprite->tile_y += dir_step_y[direction_offset];
            next_x = sprite->tile_x;
            next_y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (actor->flags1C & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            cycle_map_cell_flags(next_x, next_y, tile_mask);
            break;
        }
        if (attempt == 0) {
            if (((reference_tile_object.tile_x != sprite->tile_x || reference_tile_object.tile_y != sprite->tile_y))
                &&
                (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0)) {
                return;
            }
        }
        attempt++;
    }
    moved = attempt < 8;
    if (!moved) {
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        update_actor_status_and_mp(actor);
        return;
    }
    turn_state = &g_dungeon_status;
    actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor->pending_turn_updates--;
    turn_state->activity_counts.parts.pending_movement_count++;
    if (actor->pending_turn_updates == 0) {
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    height_result = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                      actor->ground_height - HEIGHT_STEP);
    attempt = height_result;
    if (attempt < TERRAIN_NO_FLOOR) {
        actor->ground_height = attempt;
    }

}
