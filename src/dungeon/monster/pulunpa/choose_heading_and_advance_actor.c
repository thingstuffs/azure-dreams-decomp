#include "dungeon/monster/nyuel.h"
#include "dungeon/actor/lifecycle.h"
#include "shared/tile_object.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "dungeon/item.h"
#include "dungeon/item/state.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/item/position.h"


#include "dungeon/actor/state.h"

extern s16 check_movement_clearance_and_height(s16, void *, void *, s32);
#include "dungeon/item/get_actor_height_difference_api.h"
extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/item/actor_target.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"




/*
 * Steers Pulunpa toward the nearer companion or a player-relative tile, tries clear headings, and
 * updates its path and occupancy.
 */
void choose_heading_and_advance_actor(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    s16 move_index;
    s16 stop_fallback = 0;
    s16 heading;
    u16 target_y;
    u16 state_flags;
    s32 flags;
    s32 y_offset;
    void *target;

    state_flags = g_dungeon_status.flags;

    if ((state_flags & 0x4000) || (s8)actor->movement_queue_state >= 0) {
        if ((s8)actor->movement_queue_state >= 0 || (s16)func_80174BCC(body, position, sprite, actor) == 0) {
            update_actor_status_and_mp(actor);
        } else {
            actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(state_flags & 0x2000)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, 3, 6, &body->route_room);
    flags = actor->flags1C;
    if (flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (flags & ACTOR_CONFUSED) {
            s32 turn_flags;

            target = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
            if (target != 0) {
                SpriteFrameState *target_pos = NODE_HEADER(target)->sprite;
                actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                                                    target_pos->tile_x, target_pos->tile_y,
                                                    &body->action_state_flags);
                actor->movement_queue_state &= 0x7F;
                return;
            }
            turn_flags = actor->flags14;
            if (!(turn_flags & ACTOR_CONFUSION_ROLLED)) {
                turn_flags |= ACTOR_CONFUSION_ROLLED;
                actor->flags14 = turn_flags;
                actor->facing += (generate_random_value() & 7) << 9;
            }
        } else if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
            actor->facing) != 0) {
            actor->movement_queue_state &= 0x7F;
            return;
        }
    } else if (flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (!(flags & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            } else {
                s32 dir;
                void *path_state;
                u16 target_heading;

                dir = (actor->approach_direction + (primary_actor_record->facing >> 9)) & 7;
                heading = reference_tile_object.tile_x + dir_step_x[dir];
                target_y = reference_tile_object.tile_y + dir_step_y[dir];
                if (sprite->tile_x == (u16)heading && sprite->tile_y == (u16)target_y) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }
                path_state = &body->action_state_flags;
                target_heading = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, (s16)heading,
                    (s16)target_y, path_state);
                actor->facing = target_heading;
                if (check_movement_clearance_and_height((s16)target_heading, sprite, actor, 0x20) <= 0) {
                    u8 *leader_pos = (u8 *)&reference_tile_position_alias - 0x24;
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                                                        leader_pos[0x24], leader_pos[0x25], path_state);
                }
            }
        }
    } else {
        s32 mode = sprite->room_index;
        if (mode >= 0 && (dungeon_rooms[mode].flags & 2)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else {
            if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
                target = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                    actor->facing);
                if (target != 0 && (((ActorRecord *)target)->flags1C & 0x2000)
                    && get_actor_height_difference(target, actor) < 0x81) {
                    if (check_diagonal_side_height(((actor->facing >> 9) & 0xFFFF),
                                      sprite->tile_x, sprite->tile_y,
                                      (s16)(actor->ground_height - 0x20)) != 0) {
                        actor->movement_queue_state &= 0x7F;
                        return;
                    }
                }
            }
            if (actor->flags1C & ACTOR_PLAYER_AWARE) {
                void *first_master;
                void *second_master;
                body->action_data.bytes[2] = 0;
                first_master = primary_actor_record->tail.player.familiars[0];
                if (first_master == 0 || (second_master = primary_actor_record->tail.player.familiars[1]) == 0) {
                    s32 dir;
                    s32 angle_delta;
                    s32 relative_angle;
                    angle_delta = calculate_planar_heading(reference_tile_object.tile_x, reference_tile_object.tile_y,
                                          sprite->tile_x, sprite->tile_y);
                    relative_angle = (((u16)primary_actor_record->facing) + angle_delta) & 0xFFF;
                    if (relative_angle > 0x400 && relative_angle < 0xC00) {
                        actor->approach_direction = 3;
                    } else if (relative_angle == 0x400 || relative_angle == 0xC00) {
                        actor->approach_direction = 1;
                    } else {
                        actor->approach_direction = 2;
                    }
                    dir = (actor->approach_direction + (primary_actor_record->facing >> 9)) & 7;
                    heading = reference_tile_object.tile_x + dir_step_x[dir];
                    target_y = reference_tile_object.tile_y + dir_step_y[dir];
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                                                        heading, target_y, &body->action_state_flags);
                    if (sprite->tile_x == (u16)heading && sprite->tile_y == (u16)target_y) {
                        actor->movement_queue_state &= 0x7F;
                        return;
                    }
                } else {
                    SpriteFrameState *first_pos = NODE_HEADER(first_master)->sprite;
                    SpriteFrameState *second_pos = NODE_HEADER(second_master)->sprite;
                    s16 first_distance = get_tile_chebyshev_distance(first_pos, sprite);
                    if (first_distance < get_tile_chebyshev_distance(second_pos, sprite)) {
                        actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                                                            first_pos->tile_x,
                                                                first_pos->tile_y,
                                                            &body->action_state_flags);
                        if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                                          first_pos->tile_x, first_pos->tile_y)
                                              != 0) {
                            actor->movement_queue_state &= 0x7F;
                            return;
                        }
                    } else {
                        actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                                                            second_pos->tile_x,
                                                                second_pos->tile_y,
                                                            &body->action_state_flags);
                        if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                                          first_pos->tile_x, first_pos->tile_y)
                                              != 0) {
                            actor->movement_queue_state &= 0x7F;
                            return;
                        }
                    }
                }
            } else if (body->action_data.bytes[2] == 0) {
                body->action_data.bytes[2] = 1;
                body->action_data.halves.low = ((generate_random_value() & 3) << 10) + 0x200;
            }
        }
    }
    for (move_index = 0; move_index < 8; move_index++) {
        if (body->action_data.bytes[2] != 0) {
            s32 base_heading = body->action_data.halves.low;
            if (body->action_state_flags & 2) {
                y_offset = actor_turn_angle_offsets[move_index];
                heading = base_heading - y_offset;
            } else {
                y_offset = actor_turn_angle_offsets[move_index];
                heading = base_heading + y_offset;
            }
        } else {
            s32 base_heading = actor->facing;
            if (body->action_state_flags & 2) {
                y_offset = actor_turn_angle_offsets[move_index];
                heading = base_heading - y_offset;
            } else {
                y_offset = actor_turn_angle_offsets[move_index];
                heading = base_heading + y_offset;
            }
        }
        if (check_movement_clearance_and_height(heading, sprite, actor, 0x20) > 0) {
            s32 step_offset;
            short *x_steps;

            if (move_index >= 3) {
                if ((stop_fallback != 0) || (body->action_data.bytes[2] != 0)) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }
            }
            actor->facing = heading;
            actor->path_x[actor->movement_queue_state & 0x7F] =
                sprite->tile_x;
            actor->path_y[actor->movement_queue_state & 0x7F] =
                sprite->tile_y;
            actor->movement_queue_state++;
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                          (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            step_offset = (actor->facing >> 9) & 7;
            x_steps = dir_step_x;
            x_steps += step_offset;
            sprite->tile_x += *x_steps;
            sprite->tile_y += dir_step_y[step_offset];
            cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                          (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            break;
        }
        if (move_index == 0 && reference_tile_position_alias != SPRITE_TILE_PAIR(sprite)) {
            if (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }
    }

    if (move_index >= 8) {
        actor->movement_queue_state &= 0x7F;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        update_actor_status_and_mp(actor);
        return;
    }
    actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor->pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count = ((u16)g_dungeon_status.activity_counts.parts.pending_movement_count) + 1;
    if (actor->pending_turn_updates == 0) {
        actor->movement_queue_state &= 0x7F;
        return;
    }
    move_index = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                        actor->ground_height - 0x20);
    if (move_index < 0x200) {
        actor->ground_height = move_index;
    }
}
