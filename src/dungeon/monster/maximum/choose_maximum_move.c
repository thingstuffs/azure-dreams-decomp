#include "dungeon/actor/lifecycle.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/actor_status.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "dungeon/item/state.h"
#include "sdk/libc.h"

#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/monster/maximum.h"
#include "dungeon/actor/effect.h"

extern s16 check_movement_clearance_and_height(s16, void *, void *, s16);
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"



/*
 * Steers Maximum toward nearby floor items or its movement target, tries clear headings, and
 * records the path and occupancy.
 */
void choose_maximum_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 target_x;
    s16 target_y;
    s16 turn_index;
    s32 next_angle;
    s16 limit_turns;
    s32 flags;
    u32 table_offset;
    ActorRecord *blocker;
    s32 facing_or_flags;
    s16 *turn_table;

    limit_turns = 0;
    flags = g_dungeon_status.flags;
    if ((flags & TURN_ACTORS_DONE) || ((s8)actor->movement_queue_state >= 0)) {
        if ((actor->ai_mode >= 2) ||
            (try_monster_attack(body, position, sprite, actor) == 0)) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (g_dungeon_status.active_actor == actor) {
            actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }

    if (!(flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    flags = actor->flags1C;
    if (flags & (ACTOR_CONFUSED | ACTOR_BLIND)) {
        if (flags & ACTOR_CONFUSED) {
            blocker = find_adjacent_actor(actor, sprite->tile_x,
                                  sprite->tile_y);
            if (blocker != 0) {
                SpriteFrameState *other = NODE_HEADER(blocker)->sprite;

                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    other->tile_x, other->tile_y,
                    &body->action_state_flags);
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor->flags14 & ACTOR_CONFUSION_ROLLED)) {
                actor->flags14 |= ACTOR_CONFUSION_ROLLED;
                actor->facing += (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                actor->facing) != 0) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (!(flags & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(sprite, body->route_room, actor,
                              &body->action_state_flags);
            } else {
                u32 follow_offset;

                follow_offset = (actor->approach_direction + (primary_actor_record->facing >> 9)) & 7;
                target_x = reference_tile_object.tile_x + dir_step_x[follow_offset];
                target_y = reference_tile_object.tile_y + dir_step_y[follow_offset];
                if (sprite->tile_x == (u16)target_x && sprite->tile_y == (u16)target_y) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    target_x, target_y, &body->action_state_flags);
                if (check_movement_clearance_and_height(actor->facing, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &body->action_state_flags);
                }
                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    limit_turns = 1;
                }
            }
        }
    } else {
        turn_index = find_nearest_floor_item_in_room(sprite, 0x12, &target_x, &target_y);
        if (sprite->room_index >= 0) {
            if (dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM) {
                goto call_obstacle;
            }
        }

        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            blocker = probe_directional_neighbor(actor, sprite->tile_x,
                                  sprite->tile_y, actor->facing);
            if ((blocker != 0) && (blocker->flags1C & ACTOR_PLAYER_SIDE) &&
                (get_actor_height_difference(blocker, actor) < 0x81) &&
                (check_diagonal_side_height(
                     (actor->facing >> 9) & 0xFFFF,
                     sprite->tile_x, sprite->tile_y,
                     actor->ground_height - HEIGHT_STEP) != 0)) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            if (actor->flags1C & ACTOR_PLAYER_AWARE) {
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &body->action_state_flags);
                if (test_neighbor_position_relation(sprite->tile_x,
                                       sprite->tile_y,
                                       reference_tile_object.tile_x,
                                       reference_tile_object.tile_y) != 0) {
                    if (get_actor_height_difference(primary_actor_record, actor) < 0x81) {
                        if (check_diagonal_side_height(
                                (actor->facing >> 9) & 0xFFFF,
                                sprite->tile_x, sprite->tile_y,
                                actor->ground_height - HEIGHT_STEP) != 0) {
                            actor->movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                        if (turn_index != 0) {
                            if (abs(sprite->tile_x - (u16)target_x) >= 2 ||
                                abs(sprite->tile_y - (u16)target_y) >= 2) {
                                actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                                    sprite->tile_y,
                                    target_x, target_y, &body->action_state_flags);
                            } else {
                                actor->facing = (generate_random_value() & 7) << 9;
                            }
                        }
                    }
                }
            } else {
                if (turn_index == 0) {
                    select_actor_route_target(sprite, body->route_room, actor,
                  &body->action_state_flags);
                } else {
                    if (abs(sprite->tile_x - (u16)target_x) >= 2 ||
                        abs(sprite->tile_y - (u16)target_y) >= 2) {
                        actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                            sprite->tile_y,
                            target_x, target_y, &body->action_state_flags);
                    } else {
                        actor->facing = (generate_random_value() & 7) << 9;
                    }
                }
            }
        }
    }
    goto loop_setup;
call_obstacle:
    select_actor_route_target(sprite, body->route_room, actor,
                  &body->action_state_flags);

loop_setup:
    turn_index = 0;
    turn_table = actor_turn_angle_offsets;

    for (; turn_index < 8; turn_index++) {
        facing_or_flags = actor->facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            next_angle = facing_or_flags - turn_table[turn_index];
        } else {
            next_angle = facing_or_flags + turn_table[turn_index];
        }

        if (check_movement_clearance_and_height(next_angle, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            short *x_step;

            if (turn_index >= 3 && limit_turns != 0) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            actor->facing = next_angle;
            actor->path_x[actor->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor->path_y[actor->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor->movement_queue_state++;

            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                          (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

            table_offset = FACING_DIRECTION(actor->facing);

            x_step = dir_step_x;
            x_step += table_offset;
            sprite->tile_x += *x_step;
            sprite->tile_y +=
                dir_step_y[table_offset];

            cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                          (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }

        if (turn_index == 0) {
            if (reference_tile_object.tile_x != sprite->tile_x ||
                reference_tile_object.tile_y != sprite->tile_y) {
                if (check_entity_relation(
                        actor,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
        }

    }

    if (turn_index >= 8) {
        s32 progress = actor->movement_queue_state;
        progress &= PATH_LENGTH_MASK;
        actor->movement_queue_state = progress;
        facing_or_flags = actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->action_flags = facing_or_flags;
        update_actor_status_and_mp(actor);
        return;
    }

    actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor->pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor->pending_turn_updates == 0) {
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    turn_index = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                               actor->ground_height - HEIGHT_STEP);
    if (turn_index < TERRAIN_NO_FLOOR) {
        actor->ground_height = turn_index;
    }
}
