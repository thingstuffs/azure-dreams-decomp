#include "dungeon/actor/lifecycle.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/tyrant/choose_tyrant_move_direction.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/actor_target.h"

/* Updates actor movement, choosing a direction and recording its path. */
/* Chooses Tyrant's next clear step, with a flagged nearby-target shortcut, then records the path and
 * updates tile occupancy. */
void choose_tyrant_move_direction(ActorRecord *move_work, ObjectPosition *entry_context, SpriteFrameState *position, ActorRecord *actor) {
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

    if ((state_flags & 0x4000) || (s8)actor->movement_queue_state >= 0) {
        if (actor->ai_mode >= 2 ||
            (try_begin_tyrant_attack(move_work, entry_context, position, actor) << 16) == 0) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (state->active_actor == actor) {
            actor->action_flags = 0xC008;
        }
        return;
    }

    if (!(state_flags & 0x2000)) {
        return;
    }

    update_actor_proximity_flag(position, actor, 3, 6, &move_work->route_room);
    actor_flags = actor->flags1C;
    if (actor_flags & 0x410) {
        if (actor_flags & 0x400) {
            target_link = find_adjacent_actor(actor, position->tile_x, position->tile_y);
            if (target_link != 0) {
                target_sprite = NODE_HEADER(target_link)->sprite;

                actor->facing = get_rounded_facing_and_rounding_flag(
                    position->tile_x, position->tile_y,
                    target_sprite->tile_x, target_sprite->tile_y, &move_work->action_state_flags);
                actor->movement_queue_state &= 0x7F;
                return;
            }
            {
                turn_flags = actor->flags14;

                if (!(turn_flags & 0x80000000)) {
                    actor->flags14 = turn_flags | 0x80000000;
                    turn_limit = generate_random_value();
                    current_angle = (u16)actor->facing + ((turn_limit & 7) << 9);
                    actor->facing = current_angle;
                }
            }
        } else {
            if (probe_directional_neighbor(actor, position->tile_x, position->tile_y,
                              actor->facing) != 0) {
                actor->movement_queue_state &= 0x7F;
                return;
            }
        }
    } else if (actor_flags & 0x2000) {
        if (actor->action_flags & 0x8000) {
        } else if (!(actor_flags & 0x20000)) {
            select_actor_route_target(position, move_work->route_room, actor, &move_work->action_state_flags);
        } else {
            {
                s32 direction;
                s32 offset;
                s32 target_x;
                s32 target_y;
                TileObject *target = &reference_tile_object;

                direction = (actor->approach_direction +
                             ((s32)((u16)primary_actor_record->facing << 16) >> 25)) & 7;
                offset = direction * 2;
                target_x = target->tile_position.parts.tile_x + (u16)dir_step_x[direction];
                target_y = target->tile_position.parts.tile_y + (u16)dir_step_y[direction];
                if ((position->tile_x == (u16)target_x) &&
                    (position->tile_y == (u16)target_y)) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }

                {
                    u16 *angle_work = &move_work->action_state_flags;
                    s16 next_angle = get_rounded_facing_and_rounding_flag(
                        position->tile_x, position->tile_y,
                        (s16)target_x, (s16)target_y, angle_work);

                    actor->facing = next_angle;
                    if ((check_movement_clearance_and_height(next_angle, position, actor, 0x20) << 16) <= 0) {
                        u8 *fallback = (u8 *)&reference_tile_position_alias - 0x24;

                        actor->facing = get_rounded_facing_and_rounding_flag(
                            position->tile_x, position->tile_y,
                            fallback[0x24], fallback[0x25], angle_work);
                    }
                }
            }
            {
                u8 *target = (u8 *)&reference_tile_position_alias - 0x24;

                if ((test_neighbor_position_relation(
                         position->tile_x, position->tile_y,
                         target[0x24], target[0x25]) << 16) != 0) {
                    limit_turn = 1;
                }
            }
        }
    } else {
        s32 tile_kind;
        DungeonRoom *room;
        DungeonRoom *tile_table;

        tile_kind = position->room_index;
        if (tile_kind >= 0) {
            tile_table = dungeon_rooms;
            room = &tile_table[tile_kind];
        }
        if (tile_kind >= 0 && (room->flags & 2)) {
            select_actor_route_target(position, move_work->route_room, actor, &move_work->action_state_flags);
        } else
            if (actor->action_flags & 0x8000) {
            } else {
                target_link = find_adjacent_actor(actor, position->tile_x, position->tile_y);
                if (!(move_work->action_state_flags & 0x8000)) {
                } else if (target_link == 0) {
                } else if ((check_diagonal_side_height(
                         ((actor->facing >> 9) & 0xFFFF),
                         position->tile_x, position->tile_y,
                         (s16)(actor->ground_height - 0x20)) << 16) != 0) {
                    target_sprite = NODE_HEADER(target_link)->sprite;

                    actor->facing = get_rounded_facing_and_rounding_flag(
                        position->tile_x, position->tile_y,
                        target_sprite->tile_x, target_sprite->tile_y, &move_work->action_state_flags);
                    actor->movement_queue_state &= 0x7F;
                    return;
                } else {
                    if (probe_directional_neighbor(actor, position->tile_x, position->tile_y,
                                      actor->facing) != 0) {
                        if ((check_diagonal_side_height(
                                 ((actor->facing >> 9) & 0xFFFF),
                                 position->tile_x, position->tile_y,
                                 (s16)(actor->ground_height - 0x20)) << 16) != 0) {
                            actor->movement_queue_state &= 0x7F;
                            return;
                        }
                    }
                    if (!(actor->flags1C & 0x20000)) {
                        select_actor_route_target(position, move_work->route_room, actor, &move_work->action_state_flags);
                    } else {
                        u8 *goal = (u8 *)&reference_tile_position_alias - 0x24;
                        u16 *angle_work = &move_work->action_state_flags;

                        actor->facing = get_rounded_facing_and_rounding_flag(
                            position->tile_x, position->tile_y,
                            goal[0x24], goal[0x25], angle_work);
                        if ((test_neighbor_position_relation(
                                 position->tile_x, position->tile_y,
                                 goal[0x24], goal[0x25]) << 16) != 0) {
                            if ((check_diagonal_side_height(
                                     ((actor->facing >> 9) & 0xFFFF),
                                     position->tile_x, position->tile_y,
                                     (s16)(actor->ground_height - 0x20)) << 16) != 0) {
                                actor->movement_queue_state &= 0x7F;
                                return;
                            }
                        }
                    }
                }
            }
    }

    step_index = 0;
    angle_steps = actor_turn_angle_offsets;

    for (; step_index < 8; step_index++) {
        current_angle = actor->facing;
        if (move_work->action_state_flags & 2) {
            trial_angle = current_angle - angle_steps[step_index];
        } else {
            trial_angle = current_angle + angle_steps[step_index];
        }
        if ((check_movement_clearance_and_height((s16)trial_angle, position, actor, 0x20) << 16) > 0) {
            if (step_index >= 3) {
                turn_limit = limit_turn;
                if (turn_limit != 0) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }
            }
            actor->facing = trial_angle;
            {
                actor->path_x[actor->movement_queue_state & 0x7F] = position->tile_x;
                actor->path_y[actor->movement_queue_state & 0x7F] = position->tile_y;
            }
            actor->movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                position->tile_x, position->tile_y,
                (actor->flags1C & 0x2000) ? 0x300 : 0x3000);

            {
                s32 move_offset = (actor->facing >> 8) & 0xE;
                u8 * step = (u8 *)dir_step_x;

                step += move_offset;
                position->tile_x += *step;
                position->tile_y += ((u8 *)dir_step_y)[move_offset];
            }
            cycle_map_cell_flags(
                position->tile_x, position->tile_y,
                (actor->flags1C & 0x2000) ? 0x300 : 0x3000);
            break;
        }

        if ((step_index == 0) &&
            /* BYTES: Packed halfword comparison across adjacent tile_x/tile_y bytes. */
            (reference_tile_position_alias != *(u16 *)&position->tile_x) &&
            ((check_entity_relation(
                  actor, NODE_BODY(primary_actor_record->previous_actor_header)) << 16) != 0)) {
            return;
        }
    }

    if (step_index >= 8) {
        actor->movement_queue_state &= 0x7F;
        actor->action_flags &= 0x7FFF;
        update_actor_status_and_mp(actor);
        return;
    }

    actor->action_flags &= 0x7FFF;
    move_work->route_room = position->room_index;
    actor->pending_turn_updates--;
    {
        DungeonGlobalStatus *move_state = &g_dungeon_status;

        (*(u16 *)&move_state->activity_counts.parts.pending_movement_count)++;
    }
    if (actor->pending_turn_updates == 0) {
        actor->movement_queue_state &= 0x7F;
        return;
    }

    step_index = sample_terrain_surface_height(
        (position->tile_x << 6) | 0x20,
        (position->tile_y << 6) | 0x20,
        (s16)(actor->ground_height - 0x20));
    if (step_index < 0x200) {
        actor->ground_height = step_index;
    }
    return;
}
