#include "shared/object_node.h"
#include "dungeon/item.h"
/* Ghosh tile stepping and staged actor movement. */
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "shared/actor_status.h"
#include "dungeon/level.h"
#include "dungeon/item/state.h"
#include "dungeon/monster/ghosh.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/item/actor_target.h"
#include "dungeon/item/position.h"
#include "dungeon/actor/state.h"

#include "dungeon/effect.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/movement_path_g00371.h"


/* Add one signed direction step, retaining the low tile byte. */
static __inline__ u8 advance_tile(u8 tile, const s16 *table, u16 direction)
{
    return tile + table[direction];
}

/* Choose a movement heading, advance the actor, and update its movement state. */
void choose_selfi_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 tile_mask;
    s32 target_y;
    s32 target_x;
    s16 trial_heading;
    s16 target_heading;
    s16 step_coord;
    s32 tile_y;
    u16 *heading_state;
    s32 move_result;
    s32 move_flags;
    s32 heading;
    s32 turn_index;
    s32 limit_turns;
    s16 *x_offsets;
    ActorRecord *target;
    SpriteFrameState *target_position;

    limit_turns = 0;
    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || ((s8)actor->creature.movement_queue_state >= 0)) {
        update_actor_status_and_mp(actor);
        return;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
        move_flags = actor->creature.state_flags;
        if (move_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
            if (move_flags & ACTOR_CONFUSED) {
                target = find_adjacent_actor(actor, sprite->tile_x,
                    sprite->tile_y);
                if (target != 0) {
                    target_position = NODE_HEADER(target)->sprite;
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, target_position->tile_x, target_position->tile_y,
                        &body->action_state_flags);
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                move_result = actor->creature.property_flags;
                if (!(move_result & ACTOR_CONFUSION_ROLLED)) {
                    move_result |= ACTOR_CONFUSION_ROLLED;
                    actor->creature.property_flags = move_result;
                    actor->creature.facing += (generate_random_value() & 7) << 9;
                }
            } else {
                target = probe_directional_neighbor(actor, sprite->tile_x,
                    sprite->tile_y, actor->creature.facing);
                if (target != 0) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
        } else {
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                if (move_flags & ACTOR_PLAYER_AWARE) {
                    ActorRecord **heading_ref = &primary_actor_record;
                    SpriteFrameState *position_base = &reference_tile_object;
                    short *x_table_base;
                    s32 dir_index;

                    x_table_base = dir_step_x;
                    dir_index = (actor->creature.approach_direction + ((*heading_ref)->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK;
                    target_x = position_base->tile_x + (u16)x_table_base[dir_index];
                    target_y = reference_tile_object.tile_y + (u16)dir_step_y[dir_index];
                    if ((sprite->tile_x != (target_x & 0xFFFFU))
                        || (sprite->tile_y != (target_y & 0xFFFFU))) {
                        heading_state = &body->action_state_flags;
                        target_heading = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                            sprite->tile_y, target_x, target_y,
                            heading_state);
                        actor->creature.facing = target_heading;
                        if (check_movement_clearance_and_height(target_heading, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                            actor->creature.facing =
                                get_rounded_facing_and_rounding_flag(sprite->tile_x,
                                sprite->tile_y, reference_tile_object_initial.tile_x, reference_tile_object_initial.tile_y,
                                heading_state);
                        }
                        move_result = are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x,
                            sprite->tile_y, reference_tile_object_initial.tile_x, reference_tile_object_initial.tile_y);
                        if (move_result != 0) {
                            limit_turns = 1;
                        }
                    } else {
                        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                } else {
                    select_actor_route_target(sprite, body->route_room, actor,
                        &body->action_state_flags);
                }
            }
        }
        turn_index = 0;
        x_offsets = dir_step_x;
        do {
            heading = actor->creature.facing;
            if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
                move_result = actor_turn_angle_offsets[turn_index];
                trial_heading = heading - move_result;
            } else {
                move_result = actor_turn_angle_offsets[turn_index];
                trial_heading = heading + move_result;
            }
            if (check_movement_clearance_and_height(trial_heading, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
                if (turn_index >= 3) {
                    move_result = limit_turns;
                    if (move_result != 0) {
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
                update_map_cell_flags_with_item_limit(sprite->tile_x,
                    sprite->tile_y,
                              (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
                step_coord = FACING_DIRECTION(actor->creature.facing);
                sprite->tile_x = advance_tile(sprite->tile_x, x_offsets, step_coord);
                sprite->tile_y = advance_tile(sprite->tile_y, dir_step_y, step_coord);
                step_coord = sprite->tile_x;
                tile_y = sprite->tile_y;
                if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
                    tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
                } else {
                    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
                }
                set_tile_flags_or_count_occupant(step_coord, tile_y, tile_mask);
                break;
            }
            if ((turn_index != 0) || ((reference_tile_object.tile_x == sprite->tile_x && reference_tile_object.tile_y == sprite->tile_y))
                || (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) == 0)) {
                turn_index += 1;
            } else {
                return;
            }
        } while (turn_index < DIRECTION_COUNT);
        move_result = turn_index < DIRECTION_COUNT;
        if (move_result == 0) {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            update_actor_status_and_mp(actor);
            return;
        }
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->route_room =  sprite->room_index;
        actor->creature.pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_movement_count++;
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
        turn_index = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            actor->creature.ground_height - HEIGHT_STEP);
        if (turn_index < TERRAIN_NO_FLOOR) {
            actor->creature.ground_height = turn_index;
        }
    }
}
