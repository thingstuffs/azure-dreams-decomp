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
#include "records/Rec_func_800A9E70_arg0.h"
#include "dungeon/item.h"
#include "dungeon/item/state.h"

#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/viper.h"
#include "dungeon/actor/state.h"

#include "dungeon/item/get_actor_height_difference_api.h"
extern s16 check_movement_clearance_and_height(s16, void *, void *, s32);
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/item/actor_target.h"



/* Updates an actor's movement path, trying alternate directions around obstacles. */
void update_path_with_alternate_directions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 dungeon_flags = g_dungeon_status.flags;
    s32 near_target = 0;
    s16 stop_turning;
    s32 actor_flags;
    s32 trial_angle;
    s32 facing_or_flags;
    u16 turn_flags;
    s16 turn_index;
    s32 direction_offset;
    ActorRecord *blocker;

    if ((dungeon_flags & 0x4000) || (s8)actor->movement_queue_state >= 0) {
        if (actor->ai_mode >= 2 ||
            (s16)try_dragon_attack(body, position, sprite, actor) == 0) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (g_dungeon_status.active_actor == actor) {
            actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }

    if (!(dungeon_flags & 0x2000)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, 3, 6, &body->route_room);
    actor_flags = actor->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            blocker = find_adjacent_actor(actor, sprite->tile_x,
                                  sprite->tile_y);
            if (blocker != 0) {
                SpriteFrameState *blocker_sprite = NODE_HEADER(blocker)->sprite;
                s16 target_angle = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    blocker_sprite->tile_x,
                    blocker_sprite->tile_y,
                    &body->action_state_flags);
                actor->facing = target_angle;
                actor->movement_queue_state &= 0x7F;
                return;
            }
            if (!(actor->flags14 & ACTOR_CONFUSION_ROLLED)) {
                actor->flags14 |= ACTOR_CONFUSION_ROLLED;
                actor->facing +=
                    (generate_random_value() & 7) << 9;
            }
        } else if (probe_directional_neighbor(actor, sprite->tile_x,
                          sprite->tile_y,
                          actor->facing) != 0) {
            actor->movement_queue_state &= 0x7F;
            return;
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s16 target_angle;
                s32 target_x;
                s32 target_y;
                u16 *move_flags;
                target_x = reference_tile_object.tile_x +
                    (u16)dir_step_x[(((actor->approach_direction + ((s16)((u16)primary_actor_record->facing) >> 9)) & 7) << 1) >> 1];
                target_y = reference_tile_object.tile_y +
                    (u16)dir_step_y[(((actor->approach_direction + ((s16)((u16)primary_actor_record->facing) >> 9)) & 7) << 1) >> 1];

                if (sprite->tile_x == (u16)target_x &&
                    sprite->tile_y == (u16)target_y) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }

                move_flags = &body->action_state_flags;
                target_angle = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    (s16)target_x, (s16)target_y, move_flags);
                actor->facing = target_angle;
                if (check_movement_clearance_and_height(target_angle, sprite, actor, 0x20) <= 0) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, move_flags);
                }
                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    near_target = 1;
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor,
                              &body->action_state_flags);
            }
        }
    } else {
        if (sprite->room_index >= 0 &&
            (dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(sprite, body->route_room, actor,
                          &body->action_state_flags);
        } else if (!(actor->action_flags & ACTOR_ACTION_PENDING) &&
                   !(body->action_state_flags & 0x8000)) {
            blocker = probe_directional_neighbor(actor, sprite->tile_x,
                                  sprite->tile_y,
                                  actor->facing);
            if (blocker != 0 &&
                (blocker->flags1C & ACTOR_PLAYER_SIDE) &&
                (s16)get_actor_height_difference(blocker, actor) < 0x81) {
                if (check_diagonal_side_height(
                        (actor->facing >> 9) & 0xFFFF,
                        sprite->tile_x, sprite->tile_y,
                        (s16)(actor->ground_height - 0x20)) != 0) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }
            }

            if (actor->flags1C & ACTOR_PLAYER_AWARE) {
                SpriteFrameState *target_position = &reference_tile_object;
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    target_position->tile_x, target_position->tile_y, &body->action_state_flags);
                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        target_position->tile_x, target_position->tile_y) != 0) {
                    if ((s16)get_actor_height_difference(primary_actor_record, actor) < 0x81) {
                        if (check_diagonal_side_height(
                                (actor->facing >> 9) & 0xFFFF,
                                sprite->tile_x,
                                    sprite->tile_y,
                                (s16)(actor->ground_height - 0x20)) != 0) {
                            actor->movement_queue_state &= 0x7F;
                            return;
                        }
                    }
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor,
                              &body->action_state_flags);
            }
        }
    }

    turn_index = -1;

    while (++turn_index < 8) {
        turn_flags = body->action_state_flags;
        facing_or_flags = actor->facing;
        if (turn_flags & 2) {
            trial_angle = facing_or_flags - actor_turn_angle_offsets[turn_index];
        } else {
            trial_angle = facing_or_flags + actor_turn_angle_offsets[turn_index];
        }

        if (check_movement_clearance_and_height(trial_angle, sprite, actor, 0x20) > 0) {
            short *x_step;

            if (turn_index >= 3) {
                stop_turning = near_target;
                if (stop_turning != 0) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }
            }

            actor->facing = trial_angle;
            actor->path_x[actor->movement_queue_state & 0x7F] =
                sprite->tile_x;
            actor->path_y[actor->movement_queue_state & 0x7F] =
                sprite->tile_y;
            actor->movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                sprite->tile_x, sprite->tile_y,
                (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

            x_step = dir_step_x;
            direction_offset = (actor->facing >> 9) & 7;
            x_step += direction_offset;
            sprite->tile_x += *x_step;
            sprite->tile_y += dir_step_y[direction_offset];

            cycle_map_cell_flags(
                sprite->tile_x, sprite->tile_y,
                (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            break;
        }

        if (turn_index == 0 &&
            (reference_tile_object.tile_x != sprite->tile_x || reference_tile_object.tile_y != sprite->tile_y)) {
            if (check_entity_relation(actor,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }

    }

    if (turn_index >= 8) {
        s32 progress = actor->movement_queue_state;
        progress &= 0x7F;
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
        actor->movement_queue_state &= 0x7F;
        return;
    }

    turn_index = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
        actor->ground_height - 0x20);
    if (turn_index < 0x200) {
        actor->ground_height = turn_index;
    }
}
