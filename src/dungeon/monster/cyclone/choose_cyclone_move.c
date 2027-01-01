#include "dungeon/actor/lifecycle.h"
#include "shared/object_node.h"
#include "shared/dungeon_height_query.h"
#include "shared/entity.h"
#include "dungeon/level/tile_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/monster/nyuel.h"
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
#include "dungeon/level/room_flags.h"
#include "shared/actor_property_flags.h"
#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/path_choice.h"

/*
 * Chooses Cyclone's next step and moves it to that tile. The steps are those of choose_monster_move_reaiming_while_pending,
 * but check_directional_move_and_terrain decides whether a tile is free.
 */
void choose_cyclone_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status = &g_dungeon_status;
    s32 actor_flags;
    s32 confusion_roll_mask_or_heading;
    s32 random_turn;
    s16 limit_turn;
    s16 turn_or_height;
    s16 angle;
    u16 dungeon_flags;
    ActorRecord *target_record;
    SpriteFrameState *target_sprite;
    dungeon_flags = dungeon_status->flags;
    limit_turn = 0;
    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor->creature.movement_queue_state >= 0) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_begin_monster_front_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            update_actor_status_and_mp(actor);

            return;
        }
        if (dungeon_status->active_actor == actor) {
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
            s32 property_flags;

            target_record = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
            if (target_record != NULL) {
                target_sprite = NODE_HEADER(target_record)->sprite;
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, target_sprite->tile_x,
                                                         target_sprite->tile_y, &body->action_state_flags);
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            property_flags = actor->creature.property_flags;
            confusion_roll_mask_or_heading = ACTOR_CONFUSION_ROLLED;
            if (property_flags >= 0) {
                property_flags = confusion_roll_mask_or_heading | property_flags;
                actor->creature.property_flags = property_flags;

                random_turn = generate_random_value();
                actor->creature.facing += (random_turn & DIRECTION_MASK) << DIRECTION_SHIFT;
            }
        } else {
            if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing) != NULL) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (!(actor_flags & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            } else {
                u16 next_angle;
                s32 direction = actor->creature.approach_direction;
                s32 target_x;
                s32 target_y;
                direction += primary_actor_record->creature.facing >> DIRECTION_SHIFT;
                direction &= DIRECTION_MASK;
                target_x = reference_tile_object.tile_x + (u16)dir_step_x[direction];
                target_y = reference_tile_object.tile_y + (u16)dir_step_y[direction];
                if ((sprite->tile_x == (u16)target_x) && (sprite->tile_y == (u16)target_y)) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                next_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, target_x,
                                                                  target_y, &body->action_state_flags);
                actor->creature.facing = next_angle;
                if (check_directional_move_and_terrain(next_angle, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &body->action_state_flags);
                }
                if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                                                              reference_tile_object.tile_x,
                                                              reference_tile_object.tile_y) != 0) {
                    limit_turn = 1;
                }
            }
        }
    } else {
        s8 room_index = sprite->room_index;
        if ((room_index >= 0) && (dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else {
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                target_record =
                    probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
                if (target_record != NULL) {
                    if (target_record->creature.state_flags & ACTOR_PLAYER_SIDE) {
                        if (get_actor_height_difference(target_record, actor) < PATH_STOP_DROP_LIMIT) {
                            if (check_diagonal_side_height((actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF,
                                                           sprite->tile_x, sprite->tile_y,
                                                           actor->creature.ground_height - HEIGHT_STEP) != 0) {
                                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                                return;
                            }
                        }
                    }
                }
            }
            if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            } else {
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                         reference_tile_object.tile_y, &body->action_state_flags);
                if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                                                              reference_tile_object.tile_x,
                                                              reference_tile_object.tile_y) != 0) {
                    if (get_actor_height_difference(primary_actor_record, actor) < PATH_STOP_DROP_LIMIT) {
                        if (check_diagonal_side_height((actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF,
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

    turn_or_height = 0;
    for (; turn_or_height < DIRECTION_COUNT; turn_or_height++) {
        confusion_roll_mask_or_heading = actor->creature.facing;

        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            confusion_roll_mask_or_heading -= actor_turn_angle_offsets[turn_or_height];
            angle = confusion_roll_mask_or_heading;
        } else {
            confusion_roll_mask_or_heading += actor_turn_angle_offsets[turn_or_height];
            angle = confusion_roll_mask_or_heading;
        }
        if (check_directional_move_and_terrain(angle, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            s32 direction;

            if (turn_or_height >= NEAR_PLAYER_OPTIONS && limit_turn) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            actor->creature.facing = angle;
            actor->creature.path_x[actor->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_x;
            actor->creature.path_y[actor->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_y;
            actor->creature.movement_queue_state++;
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                                  (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                      ? (TILE_PLAYER_SIDE_COUNT_MASK)
                                                      : (TILE_OTHER_SIDE_COUNT_MASK));
            direction = FACING_DIRECTION(actor->creature.facing);
            sprite->tile_x += dir_step_x[direction];
            sprite->tile_y += dir_step_y[direction];
            set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                             (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                 ? (TILE_PLAYER_SIDE_COUNT_MASK)
                                                 : (TILE_OTHER_SIDE_COUNT_MASK));
            break;
        }
        if (turn_or_height == 0) {
            if (reference_tile_object.tile_x != sprite->tile_x || reference_tile_object.tile_y != sprite->tile_y) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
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
