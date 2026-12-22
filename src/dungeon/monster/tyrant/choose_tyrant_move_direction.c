#include "dungeon/actor/lifecycle.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/tyrant/choose_tyrant_move_direction.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state.h"

/* Updates actor movement, choosing a direction and recording its path. */
/* Chooses Tyrant's next clear step, with a flagged nearby-target shortcut, then records the path and
 * updates tile occupancy. */
void choose_tyrant_move_direction(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
            (s16)try_begin_tyrant_attack(body, position, sprite, actor) == 0) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (state->active_actor == actor) {
            actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }

    if (!(state_flags & 0x2000)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, 3, 6, &body->route_room);
    actor_flags = actor->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            target_link = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
            if (target_link != 0) {
                target_sprite = NODE_HEADER(target_link)->sprite;

                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    target_sprite->tile_x, target_sprite->tile_y, &body->action_state_flags);
                actor->movement_queue_state &= 0x7F;
                return;
            }
            turn_flags = actor->flags14;

            if (!(turn_flags & ACTOR_CONFUSION_ROLLED)) {
                actor->flags14 = turn_flags | ACTOR_CONFUSION_ROLLED;
                turn_limit = generate_random_value();
                current_angle = (u16)actor->facing + ((turn_limit & 7) << 9);
                actor->facing = current_angle;
            }
        } else {
            if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                              actor->facing) != 0) {
                actor->movement_queue_state &= 0x7F;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->action_flags & ACTOR_ACTION_PENDING) {
        } else if (!(actor_flags & ACTOR_PLAYER_AWARE)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else {
            u16 *angle_work;
            s16 next_angle;
            s32 direction;
            s32 offset;
            s32 target_x;
            s32 target_y;
            u8 *target_2;

            direction = (actor->approach_direction +
                         ((s16)((u16)primary_actor_record->facing) >> 9)) & 7;
            offset = direction * 2;
            target_x = reference_tile_object.tile_x + (u16)dir_step_x[direction];
            target_y = reference_tile_object.tile_y + (u16)dir_step_y[direction];
            if ((sprite->tile_x == (u16)target_x) &&
                (sprite->tile_y == (u16)target_y)) {
                actor->movement_queue_state &= 0x7F;
                return;
            }

            angle_work = &body->action_state_flags;
            next_angle = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                (s16)target_x, (s16)target_y, angle_work);

            actor->facing = next_angle;
            if ((s16)check_movement_clearance_and_height(next_angle, sprite, actor, 0x20) <= 0) {
                u8 *fallback = (u8 *)&reference_tile_position_alias - 0x24;

                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    fallback[0x24], fallback[0x25], angle_work);
            }
            target_2 = (u8 *)&reference_tile_position_alias - 0x24;

            if (test_neighbor_position_relation(
                     sprite->tile_x, sprite->tile_y,
                     target_2[0x24], target_2[0x25]) != 0) {
                limit_turn = 1;
            }
        }
    } else {
        s32 tile_kind;
        DungeonRoom *room;
        DungeonRoom *tile_table;

        tile_kind = sprite->room_index;
        if (tile_kind >= 0) {
            tile_table = dungeon_rooms;
            room = &tile_table[tile_kind];
        }
        if (tile_kind >= 0 && (room->flags & 2)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
            } else {
                target_link = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
                if (!(body->action_state_flags & 0x8000)) {
                } else if (target_link == 0) {
                } else if (check_diagonal_side_height(
                         ((actor->facing >> 9) & 0xFFFF),
                         sprite->tile_x, sprite->tile_y,
                         (s16)(actor->ground_height - 0x20)) != 0) {
                    target_sprite = NODE_HEADER(target_link)->sprite;

                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        target_sprite->tile_x, target_sprite->tile_y, &body->action_state_flags);
                    actor->movement_queue_state &= 0x7F;
                    return;
                } else {
                    if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                                      actor->facing) != 0) {
                        if (check_diagonal_side_height(
                                 ((actor->facing >> 9) & 0xFFFF),
                                 sprite->tile_x, sprite->tile_y,
                                 (s16)(actor->ground_height - 0x20)) != 0) {
                            actor->movement_queue_state &= 0x7F;
                            return;
                        }
                    }
                    if (!(actor->flags1C & ACTOR_PLAYER_AWARE)) {
                        select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
                    } else {
                        u8 *goal = (u8 *)&reference_tile_position_alias - 0x24;
                        u16 *angle_work = &body->action_state_flags;

                        actor->facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y,
                            goal[0x24], goal[0x25], angle_work);
                        if (test_neighbor_position_relation(
                                 sprite->tile_x, sprite->tile_y,
                                 goal[0x24], goal[0x25]) != 0) {
                            if (check_diagonal_side_height(
                                     ((actor->facing >> 9) & 0xFFFF),
                                     sprite->tile_x, sprite->tile_y,
                                     (s16)(actor->ground_height - 0x20)) != 0) {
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
        if (body->action_state_flags & 2) {
            trial_angle = current_angle - angle_steps[step_index];
        } else {
            trial_angle = current_angle + angle_steps[step_index];
        }
        if ((s16)check_movement_clearance_and_height((s16)trial_angle, sprite, actor, 0x20) > 0) {
            s32 move_offset;
            short *step;

            if (step_index >= 3) {
                turn_limit = limit_turn;
                if (turn_limit != 0) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }
            }
            actor->facing = trial_angle;
            actor->path_x[actor->movement_queue_state & 0x7F] = sprite->tile_x;
            actor->path_y[actor->movement_queue_state & 0x7F] = sprite->tile_y;
            actor->movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                sprite->tile_x, sprite->tile_y,
                (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

            move_offset = (actor->facing >> 9) & 7;
            step = dir_step_x;

            step += move_offset;
            sprite->tile_x += *step;
            sprite->tile_y += dir_step_y[move_offset];
            cycle_map_cell_flags(
                sprite->tile_x, sprite->tile_y,
                (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            break;
        }

        if ((step_index == 0) &&
            /* BYTES: Packed halfword comparison across adjacent tile_x/tile_y bytes. */
            (reference_tile_position_alias != SPRITE_TILE_PAIR(sprite)) &&
            ((check_entity_relation(
                  actor, NODE_BODY(primary_actor_record->previous_actor_header)) << 16) != 0)) {
            return;
        }
    }

    if (step_index >= 8) {
        actor->movement_queue_state &= 0x7F;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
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

    step_index = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
        actor->ground_height - 0x20);
    if (step_index < 0x200) {
        actor->ground_height = step_index;
    }
}
