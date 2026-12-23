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

s16 check_movement_clearance_and_height(s16, void *, void *, s16);
#include "dungeon/item/actor_target.h"
#include "dungeon/item/position.h"
#include "dungeon/actor/state.h"

#include "dungeon/effect.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"

/* BYTES: reference_tile_object under a second symbol; with one symbol the calls differ. */
extern SpriteFrameState D_80082E80;

/* Add one signed direction step, retaining the low tile byte. */
static __inline__ u8 advance_tile(u8 tile, const s16 *table, u16 direction)
{
    return tile + table[direction];
}

/* Choose a movement heading, advance the actor, and update its movement state. */
void advance_boss_actor_movement_state(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectNodeHeader *previous_node;
    ActorRecord *previous_actor;
    s32 tile_mask;
    s16 *turn_offsets;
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
    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || ((s8)actor->movement_queue_state >= 0)) {
        update_actor_status_and_mp(actor);
        return;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
        move_flags = actor->flags1C;
        if (move_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
            if (move_flags & ACTOR_CONFUSED) {
                target = find_adjacent_actor(actor, sprite->tile_x,
                    sprite->tile_y);
                if (target != 0) {
                    target_position = NODE_HEADER(target)->sprite;
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, target_position->tile_x, target_position->tile_y,
                        &body->action_state_flags);
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                move_result = actor->flags14;
                if (!(move_result & ACTOR_CONFUSION_ROLLED)) {
                    move_result |= ACTOR_CONFUSION_ROLLED;
                    actor->flags14 = move_result;
                    actor->facing += (generate_random_value() & 7) << 9;
                }
            } else {
                target = probe_directional_neighbor(actor, sprite->tile_x,
                    sprite->tile_y, actor->facing);
                if (target != 0) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
        } else {
            if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
                if (move_flags & ACTOR_PLAYER_AWARE) {
                    ActorRecord **heading_ref = &primary_actor_record;
                    SpriteFrameState *position_base = &reference_tile_object;
                    short *x_table_base;
                    s32 dir_index;

                    x_table_base = dir_step_x;
                    dir_index = ((actor->approach_direction + ((*heading_ref)->facing >> 9)) & 7) * 2;
                    target_x = position_base->tile_x + (u16)x_table_base[dir_index >> 1];
                    target_y = reference_tile_object.tile_y + (u16)dir_step_y[dir_index >> 1];
                    if ((sprite->tile_x != (target_x & 0xFFFFU))
                        || (sprite->tile_y != (target_y & 0xFFFFU))) {
                        heading_state = &body->action_state_flags;
                        target_heading = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                            sprite->tile_y, target_x, target_y,
                            heading_state);
                        actor->facing = target_heading;
                        if (check_movement_clearance_and_height(target_heading, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                            actor->facing =
                                get_rounded_facing_and_rounding_flag(sprite->tile_x,
                                sprite->tile_y, D_80082E80.tile_x, D_80082E80.tile_y,
                                heading_state);
                        }
                        move_result = test_neighbor_position_relation(sprite->tile_x,
                            sprite->tile_y, D_80082E80.tile_x, D_80082E80.tile_y);
                        if (move_result != 0) {
                            limit_turns = 1;
                        }
                    } else {
                        actor->movement_queue_state &= PATH_LENGTH_MASK;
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
        turn_offsets = actor_turn_angle_offsets;
        do {
            heading = actor->facing;
            if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
                move_result = *turn_offsets;
                trial_heading = heading - move_result;
            } else {
                move_result = *turn_offsets;
                trial_heading = heading + move_result;
            }
            if (check_movement_clearance_and_height(trial_heading, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
                if (turn_index >= 3) {
                    move_result = limit_turns;
                    if (move_result != 0) {
                        actor->movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                }
                actor->facing = trial_heading;
                actor->path_x[actor->movement_queue_state & PATH_LENGTH_MASK] =
                    sprite->tile_x;
                actor->path_y[actor->movement_queue_state & PATH_LENGTH_MASK] =
                    sprite->tile_y;
                actor->movement_queue_state++;
                update_map_cell_flags_with_item_limit(sprite->tile_x,
                    sprite->tile_y,
                              (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
                step_coord = FACING_DIRECTION(actor->facing);
                sprite->tile_x = advance_tile(sprite->tile_x, x_offsets, step_coord);
                sprite->tile_y = advance_tile(sprite->tile_y, dir_step_y, step_coord);
                step_coord = sprite->tile_x;
                tile_y = sprite->tile_y;
                if (actor->flags1C & ACTOR_PLAYER_SIDE) {
                    tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
                } else {
                    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
                }
                cycle_map_cell_flags(step_coord, tile_y, tile_mask);
                break;
            }
            if ((turn_index != 0) || ((reference_tile_object.tile_x == sprite->tile_x && reference_tile_object.tile_y == sprite->tile_y))
                || (check_entity_relation(actor, (previous_node = primary_actor_record->previous_actor_header,
                    previous_actor = NODE_BODY(previous_node))) == 0)) {
                turn_index += 1;
                turn_offsets += 1;
            } else {
                return;
            }
        } while (turn_index < 8);
        move_result = turn_index < 8;
        if (move_result == 0) {
            actor->movement_queue_state &= PATH_LENGTH_MASK;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            update_actor_status_and_mp(actor);
            return;
        }
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->route_room =  sprite->room_index;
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
}
