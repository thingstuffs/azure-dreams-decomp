#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/actor_status.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/stale_bank_imports.h"
#include "dungeon/globals.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo_old.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/monster/path_choice.h"

/* Chooses the actor's heading and, unless it must stay, moves it one tile, records the old tile in its path and
 * spends a turn update. */
void step_beldo_old_toward_target(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_state = &beldo_old_dungeon_status;
    u16 dungeon_flags = dungeon_state->flags;
    s16 limit_detour = 0;
    s32 actor_flags;
    s32 trial_angle;
    s32 facing_or_flags;
    u16 turn_flags;
    s16 turn_or_height;
    s32 direction;
    ActorRecord *neighbor;

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor->creature.movement_queue_state >= 0) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            return_zero_beldo_hook(body, position, sprite, actor) == 0) {
            beldo_old_update_actor_status_and_food(actor);
            return;
        }
        if (dungeon_state->active_actor == actor) {
            actor->creature.action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(dungeon_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    beldo_old_update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor->creature.state_flags;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            neighbor = beldo_old_find_valid_monster_neighbor(actor, sprite->tile_x,
                                                             sprite->tile_y);
            if (neighbor != NULL) {
                SpriteFrameState *neighbor_sprite = NODE_HEADER(neighbor)->sprite;
                s16 target_angle = beldo_old_get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    neighbor_sprite->tile_x,
                    neighbor_sprite->tile_y,
                    &body->action_state_flags);
                actor->creature.facing = target_angle;
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
                actor->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.facing +=
                    (beldo_old_generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
            }
        } else {
            if (beldo_old_place_actor_at_directional_neighbor(actor, sprite->tile_x,
                                                              sprite->tile_y,
                                                              actor->creature.facing) != NULL) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s32 approach;
                s16 target_angle;
                s32 target_x;
                s32 target_y;
                u16 *turn_state;

                approach = (actor->creature.approach_direction +
                            (beldo_old_target_actor->creature.facing >> DIRECTION_SHIFT)) &
                           DIRECTION_MASK;
                target_x = beldo_old_reference_tile_object.tile_x + (u16)beldo_old_direction_tile_x_steps[approach];
                target_y = beldo_old_reference_tile_object.tile_y + (u16)beldo_old_direction_tile_y_steps[approach];

                if (sprite->tile_x == (u16)target_x &&
                    sprite->tile_y == (u16)target_y) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                turn_state = &body->action_state_flags;
                target_angle = beldo_old_get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    (s16)target_x, (s16)target_y, turn_state);
                actor->creature.facing = target_angle;
                if (beldo_old_check_directional_move_and_terrain(target_angle, sprite, actor,
                                                                 HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor->creature.facing = beldo_old_get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        beldo_old_reference_tile_object.tile_x, beldo_old_reference_tile_object.tile_y, turn_state);
                }
                if (beldo_old_compare_monster_neighbor_values(
                        sprite->tile_x, sprite->tile_y,
                        beldo_old_reference_tile_object.tile_x, beldo_old_reference_tile_object.tile_y) != 0) {
                    limit_detour = 1;
                }
            } else {
                beldo_old_select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
        }
    } else if (sprite->room_index >= 0 &&
               beldo_old_dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM) {
        beldo_old_select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
    } else if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
        neighbor = beldo_old_place_actor_at_directional_neighbor(actor, sprite->tile_x,
                                                                 sprite->tile_y,
                                                                 actor->creature.facing);
        if (neighbor != NULL &&
            (neighbor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            beldo_old_get_actor_height_difference(neighbor, actor) < PATH_STOP_DROP_LIMIT) {
            if (beldo_old_check_diagonal_side_height(
                    (actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF,
                    sprite->tile_x, sprite->tile_y,
                    actor->creature.ground_height - HEIGHT_STEP) != 0) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
            SpriteFrameState *reference_sprite = &beldo_old_reference_tile_object;
            actor->creature.facing = beldo_old_get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_sprite->tile_x, reference_sprite->tile_y, &body->action_state_flags);
            if (beldo_old_compare_monster_neighbor_values(
                    sprite->tile_x, sprite->tile_y,
                    reference_sprite->tile_x, reference_sprite->tile_y) != 0) {
                if (beldo_old_get_actor_height_difference(beldo_old_target_actor, actor) < PATH_STOP_DROP_LIMIT) {
                    if (beldo_old_check_diagonal_side_height(
                            (actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF,
                            sprite->tile_x,
                            sprite->tile_y,
                            actor->creature.ground_height - HEIGHT_STEP) != 0) {
                        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                }
            }
        } else {
            beldo_old_select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        }
    }

    turn_or_height = -1;

    while (++turn_or_height < DIRECTION_COUNT) {
        turn_flags = body->action_state_flags;
        facing_or_flags = actor->creature.facing;
        if (turn_flags & ACTION_FACING_ROUNDED_UP) {
            trial_angle = facing_or_flags - beldo_turn_angle_steps[turn_or_height];
        } else {
            trial_angle = facing_or_flags + beldo_turn_angle_steps[turn_or_height];
        }

        if (beldo_old_check_directional_move_and_terrain(trial_angle, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            s16 *x_step;

            if (turn_or_height >= NEAR_PLAYER_OPTIONS && limit_detour != 0) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            actor->creature.facing = trial_angle;
            actor->creature.path_x[actor->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor->creature.path_y[actor->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor->creature.movement_queue_state++;

            beldo_old_update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                                            (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                                ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                : TILE_OTHER_SIDE_COUNT_MASK);

            x_step = beldo_old_direction_tile_x_steps;
            direction = FACING_DIRECTION(actor->creature.facing);
            x_step += direction;
            sprite->tile_x += *x_step;
            sprite->tile_y += beldo_old_direction_tile_y_steps[direction];

            beldo_old_set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                                       (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                           ? TILE_PLAYER_SIDE_COUNT_MASK
                                                           : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }

        if (turn_or_height == 0 &&
            (beldo_old_reference_tile_object.tile_x != sprite->tile_x ||
             beldo_old_reference_tile_object.tile_y != sprite->tile_y)) {
            if (beldo_old_move_actor_after_in_turn_order(
                    actor, NODE_BODY(beldo_old_target_actor->creature.previous_actor_header)) != 0) {
                return;
            }
        }
    }

    if (turn_or_height >= DIRECTION_COUNT) {
        s32 path_length = actor->creature.movement_queue_state;
        path_length &= PATH_LENGTH_MASK;
        actor->creature.movement_queue_state = path_length;
        facing_or_flags = actor->creature.action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->creature.action_flags = facing_or_flags;
        beldo_old_update_actor_status_and_food(actor);
        return;
    }

    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor->creature.pending_turn_updates--;
    beldo_old_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor->creature.pending_turn_updates == 0) {
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    turn_or_height = beldo_old_sample_terrain_surface_height(
        tile_origin(sprite->tile_x) | TILE_SIZE / 2,
        tile_origin(sprite->tile_y) | TILE_SIZE / 2,
        actor->creature.ground_height - HEIGHT_STEP);
    if (turn_or_height < TERRAIN_NO_FLOOR) {
        actor->creature.ground_height = turn_or_height;
    }
}
