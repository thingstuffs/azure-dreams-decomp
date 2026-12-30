#include "shared/object_node.h"
#include "dungeon/item.h"
/* Chooses Selfi's next step, records the old tile in her path and updates tile occupancy. */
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
#include "dungeon/monster/frog/turns_movement_and_floor_contact.h"

/* Add one signed direction step, retaining the low tile byte. */
static __inline__ u8 advance_tile(u8 tile, const s16 *table, u16 direction) {
    return tile + table[direction];
}

/* Chooses Selfi's next step in the Ghosh encounter: toward a tile beside the player when aware of the player, with
 * other headings if it is blocked, and moves the tile occupancy. */
void choose_selfi_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                       ActorRecord *actor) {
    s32 target_y;
    s32 target_x;
    s16 trial_heading;
    s16 target_heading;
    u16 *rounding_flags;
    s32 flags_turn_or_result;
    s32 state_flags;
    s32 heading;
    s32 turn_or_height;
    s32 limit_turns;
    s16 *x_offsets;
    ActorRecord *target;
    SpriteFrameState *target_sprite;

    limit_turns = 0;
    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || ((s8)actor->creature.movement_queue_state >= 0)) {
        update_actor_status_and_mp(actor);
        return;
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    state_flags = actor->creature.state_flags;
    if (state_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (state_flags & ACTOR_CONFUSED) {
            target = find_adjacent_actor(actor, sprite->tile_x,
                                         sprite->tile_y);
            if (target != NULL) {
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, target_sprite->tile_x,
                                                         target_sprite->tile_y, &body->action_state_flags);
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            flags_turn_or_result = actor->creature.property_flags;
            if (!(flags_turn_or_result & ACTOR_CONFUSION_ROLLED)) {
                flags_turn_or_result |= ACTOR_CONFUSION_ROLLED;
                actor->creature.property_flags = flags_turn_or_result;
                actor->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
            }
        } else {
            target = probe_directional_neighbor(actor, sprite->tile_x,
                                                sprite->tile_y, actor->creature.facing);
            if (target != NULL) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else {
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (state_flags & ACTOR_PLAYER_AWARE) {
                s32 dir_index;

                dir_index =
                    (actor->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) &
                    DIRECTION_MASK;
                target_x = reference_tile_object.tile_x + (u16)dir_step_x[dir_index];
                target_y = reference_tile_object.tile_y + (u16)dir_step_y[dir_index];
                if ((sprite->tile_x != (target_x & 0xFFFFU)) ||
                    (sprite->tile_y != (target_y & 0xFFFFU))) {
                    rounding_flags = &body->action_state_flags;
                    target_heading = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                                                                          sprite->tile_y, target_x, target_y,
                                                                          rounding_flags);
                    actor->creature.facing = target_heading;
                    if (check_movement_clearance_and_height(target_heading, sprite, actor, HEIGHT_STEP) <=
                        MOVE_BLOCKED) {
                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y, reference_tile_object_initial.tile_x,
                            reference_tile_object_initial.tile_y, rounding_flags);
                    }
                    flags_turn_or_result = are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y, reference_tile_object_initial.tile_x,
                        reference_tile_object_initial.tile_y);
                    if (flags_turn_or_result != 0) {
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

    turn_or_height = 0;
    x_offsets = dir_step_x;
    do {
        heading = actor->creature.facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            flags_turn_or_result = actor_turn_angle_offsets[turn_or_height];
            trial_heading = heading - flags_turn_or_result;
        } else {
            flags_turn_or_result = actor_turn_angle_offsets[turn_or_height];
            trial_heading = heading + flags_turn_or_result;
        }
        if (check_movement_clearance_and_height(trial_heading, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            s16 direction;

            if (turn_or_height >= GHOSH_NEAR_TURN_TRIES) {
                flags_turn_or_result = limit_turns;
                if (flags_turn_or_result != 0) {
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
            direction = FACING_DIRECTION(actor->creature.facing);
            sprite->tile_x = advance_tile(sprite->tile_x, x_offsets, direction);
            sprite->tile_y = advance_tile(sprite->tile_y, dir_step_y, direction);
            set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                             (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                 ? TILE_PLAYER_SIDE_COUNT_MASK
                                                 : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }

        if ((turn_or_height != 0) ||
            (reference_tile_object.tile_x == sprite->tile_x && reference_tile_object.tile_y == sprite->tile_y) ||
            (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) ==
             0)) {
            turn_or_height += 1;
        } else {
            return;
        }
    } while (turn_or_height < DIRECTION_COUNT);

    flags_turn_or_result = turn_or_height < DIRECTION_COUNT;
    if (flags_turn_or_result == 0) {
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
