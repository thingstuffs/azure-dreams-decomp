#include "dungeon/actor/lifecycle.h"
#include "shared/tile_object.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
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


typedef struct S_8017405C_1 {
    u8 pad_00[0x24];
    union {
        struct { u8 v; } at00;
        struct { u16 v; } at00u;
        struct { u8 pad[0x1]; u8 v; } at01;
    } unk_24;   /* overlapping accesses */
    s8 unk_26;
} S_8017405C_1;   /* c in choose_heading_and_advance_actor */

typedef struct S_8017405C_2_pre {
    void * unk_00;
    u8 pad_04[0x10];
} S_8017405C_2_pre;   /* the 0x14 bytes before e in choose_heading_and_advance_actor, addressed as e[-1] */


typedef struct S_8017405C_3 {
    u8 pad_00[0x24];
    u8 unk_24;
    u8 unk_25;
} S_8017405C_3;   /* e2 in choose_heading_and_advance_actor */



typedef struct S_8017405C_7_pre {
    void * unk_00;
    u8 pad_04[0x10];
} S_8017405C_7_pre;   /* the 0x14 bytes before pa in choose_heading_and_advance_actor, addressed as pa[-1] */

typedef struct S_8017405C_8_pre {
    void * unk_00;
    u8 pad_04[0x10];
} S_8017405C_8_pre;   /* the 0x14 bytes before pb in choose_heading_and_advance_actor, addressed as pb[-1] */

typedef struct S_8017405C_9 {
    u8 pad_00[0x24];
    u8 unk_24;
    u8 unk_25;
} S_8017405C_9;   /* p2 in choose_heading_and_advance_actor */

typedef struct S_8017405C_10 {
    u8 pad_00[0x24];
    u8 unk_24;
    u8 unk_25;
} S_8017405C_10;   /* p1 in choose_heading_and_advance_actor */





#include "dungeon/actor/state.h"

extern s16 check_movement_clearance_and_height(s16, void *, void *, s32);
#include "dungeon/item/get_actor_height_difference_api.h"
extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/item/actor_target.h"

extern s16 sample_terrain_surface_height(s32, s32, s16);
extern s16 func_80174BCC(void *, s32, void *, void *);

extern u16 reference_tile_position_alias;


/*
 * Steers Pulunpa toward the nearer companion or a player-relative tile, tries clear headings, and
 * updates its path and occupancy.
 */
void choose_heading_and_advance_actor(ActorRecord *body, s32 action, S_8017405C_1 *actor, ActorRecord *movement)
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

    if ((state_flags & 0x4000) || (s8)movement->movement_queue_state >= 0) {
        if ((s8)movement->movement_queue_state >= 0 || func_80174BCC(body, action, actor, movement) == 0) {
            update_actor_status_and_mp(movement);
        } else {
            movement->action_flags = 0xC008;
        }
        return;
    }
    if (!(state_flags & 0x2000)) {
        return;
    }

    update_actor_proximity_flag((SpriteFrameState *)actor, movement, 3, 6, &body->route_room);
    flags = movement->flags1C;
    if (flags & 0x410) {
        if (flags & 0x400) {
            target = find_adjacent_actor(movement, actor->unk_24.at00.v, actor->unk_24.at01.v);
            if (target != 0) {
                S_8017405C_3 *target_pos = ((S_8017405C_2_pre *)target)[-1].unk_00;
                movement->facing = get_rounded_facing_and_rounding_flag(actor->unk_24.at00.v, actor->unk_24.at01.v,
                                                    target_pos->unk_24, target_pos->unk_25,
                                                    &body->action_state_flags);
                movement->movement_queue_state &= 0x7F;
                return;
            }
            {
                s32 turn_flags = movement->flags14;
                if (!(turn_flags & 0x80000000)) {
                    turn_flags |= 0x80000000;
                    movement->flags14 = turn_flags;
                    movement->facing += (generate_random_value() & 7) << 9;
                }
            }
        } else if (probe_directional_neighbor(movement, actor->unk_24.at00.v, actor->unk_24.at01.v,
            movement->facing) != 0) {
            movement->movement_queue_state &= 0x7F;
            return;
        }
    } else if (flags & 0x2000) {
        if (!(movement->action_flags & 0x8000)) {
            if (!(flags & 0x20000)) {
                select_actor_route_target((SpriteFrameState *)actor, body->route_room, movement, &body->action_state_flags);
            } else {
                {
                    s32 dir;
                    dir = (movement->approach_direction + (primary_actor_record->facing >> 9)) & 7;
                    heading = reference_tile_object.tile_x + dir_step_x[dir];
                    target_y = reference_tile_object.tile_y + dir_step_y[dir];
                    if (actor->unk_24.at00.v == (u16)heading && actor->unk_24.at01.v == (u16)target_y) {
                        movement->movement_queue_state &= 0x7F;
                        return;
                    }
                }
                {
                    void *path_state = &body->action_state_flags;
                    u16 target_heading = get_rounded_facing_and_rounding_flag(actor->unk_24.at00.v, actor->unk_24.at01.v, (s16)heading,
                        (s16)target_y, path_state);
                    movement->facing = target_heading;
                    if (check_movement_clearance_and_height((s16)target_heading, actor, movement, 0x20) <= 0) {
                        u8 *leader_pos = (u8 *)&reference_tile_position_alias - 0x24;
                        movement->facing = get_rounded_facing_and_rounding_flag(actor->unk_24.at00.v, actor->unk_24.at01.v,
                                                            leader_pos[0x24], leader_pos[0x25], path_state);
                    }
                }
            }
        }
    } else {
        s32 mode = actor->unk_26;
        if (mode >= 0 && (dungeon_rooms[mode].flags & 2)) {
            select_actor_route_target((SpriteFrameState *)actor, body->route_room, movement, &body->action_state_flags);
        } else {
            if (!(movement->action_flags & 0x8000)) {
                target = probe_directional_neighbor(movement, actor->unk_24.at00.v, actor->unk_24.at01.v,
                    movement->facing);
                if (target != 0 && (((ActorRecord *)target)->flags1C & 0x2000)
                    && get_actor_height_difference(target, movement) < 0x81) {
                    if (check_diagonal_side_height(((movement->facing >> 9) & 0xFFFF),
                                      actor->unk_24.at00.v, actor->unk_24.at01.v,
                                      (s16)(movement->ground_height - 0x20)) != 0) {
                        movement->movement_queue_state &= 0x7F;
                        return;
                    }
                }
            }
            if (movement->flags1C & 0x20000) {
                S_8017405C_7_pre *first_master;
                S_8017405C_8_pre *second_master;
                body->unk_A4.bytes[2] = 0;
                first_master = primary_actor_record->unk_AC.address;
                if (first_master == 0 || (second_master = primary_actor_record->unk_B0.address) == 0) {
                    {
                        SpriteFrameState *leader_pos = &reference_tile_object;
                        s32 angle_delta;
                        s32 relative_angle;
                        angle_delta = calculate_planar_heading(leader_pos->tile_x, leader_pos->tile_y,
                                              actor->unk_24.at00.v, actor->unk_24.at01.v);
                        relative_angle = (((u16)primary_actor_record->facing) + angle_delta) & 0xFFF;
                        if (relative_angle > 0x400 && relative_angle < 0xC00) {
                            movement->approach_direction = 3;
                        } else if (relative_angle == 0x400 || relative_angle == 0xC00) {
                            movement->approach_direction = 1;
                        } else {
                            movement->approach_direction = 2;
                        }
                    }
                    {
                        s32 dir;
                        dir = (movement->approach_direction + (primary_actor_record->facing >> 9)) & 7;
                        heading = reference_tile_object.tile_x + dir_step_x[dir];
                        target_y = reference_tile_object.tile_y + dir_step_y[dir];
                        movement->facing = get_rounded_facing_and_rounding_flag(actor->unk_24.at00.v, actor->unk_24.at01.v,
                                                            heading, target_y, &body->action_state_flags);
                        if (actor->unk_24.at00.v == (u16)heading && actor->unk_24.at01.v == (u16)target_y) {
                            movement->movement_queue_state &= 0x7F;
                            return;
                        }
                    }
                } else {
                    S_8017405C_9 *first_pos = first_master[-1].unk_00;
                    S_8017405C_10 *second_pos = second_master[-1].unk_00;
                    s16 first_distance = get_tile_chebyshev_distance(first_pos, actor);
                    if (first_distance < get_tile_chebyshev_distance(second_pos, actor)) {
                        movement->facing = get_rounded_facing_and_rounding_flag(actor->unk_24.at00.v, actor->unk_24.at01.v,
                                                            first_pos->unk_24,
                                                                first_pos->unk_25,
                                                            &body->action_state_flags);
                        if (test_neighbor_position_relation(actor->unk_24.at00.v, actor->unk_24.at01.v,
                                          first_pos->unk_24, first_pos->unk_25)
                                              != 0) {
                            movement->movement_queue_state &= 0x7F;
                            return;
                        }
                    } else {
                        movement->facing = get_rounded_facing_and_rounding_flag(actor->unk_24.at00.v, actor->unk_24.at01.v,
                                                            second_pos->unk_24,
                                                                second_pos->unk_25,
                                                            &body->action_state_flags);
                        if (test_neighbor_position_relation(actor->unk_24.at00.v, actor->unk_24.at01.v,
                                          first_pos->unk_24, first_pos->unk_25)
                                              != 0) {
                            movement->movement_queue_state &= 0x7F;
                            return;
                        }
                    }
                }
            } else if (body->unk_A4.bytes[2] == 0) {
                body->unk_A4.bytes[2] = 1;
                body->unk_A4.halves.low = ((generate_random_value() & 3) << 10) + 0x200;
            }
        }
    }
    {
        for (move_index = 0; move_index < 8; move_index++) {
            if (body->unk_A4.bytes[2] != 0) {
                s32 base_heading = body->unk_A4.halves.low;
                if (body->action_state_flags & 2) {
                    y_offset = actor_turn_angle_offsets[move_index];
                    heading = base_heading - y_offset;
                } else {
                    y_offset = actor_turn_angle_offsets[move_index];
                    heading = base_heading + y_offset;
                }
            } else {
                target = ((u8 *)(movement->facing));
                if (body->action_state_flags & 2) {
                    y_offset = actor_turn_angle_offsets[move_index];
                    heading = (s32)(u8 *)target - y_offset;
                } else {
                    y_offset = actor_turn_angle_offsets[move_index];
                    heading = (s32)(u8 *)target + y_offset;
                }
            }
            if (check_movement_clearance_and_height(heading, actor, movement, 0x20) > 0) {
                if (move_index >= 3) {
                    if ((stop_fallback != 0) || (body->unk_A4.bytes[2] != 0)) {
                        movement->movement_queue_state &= 0x7F;
                        return;
                    }
                }
                movement->facing = heading;
                movement->path_x[movement->movement_queue_state & 0x7F] =
                    actor->unk_24.at00.v;
                movement->path_y[movement->movement_queue_state & 0x7F] =
                    actor->unk_24.at01.v;
                movement->movement_queue_state = movement->movement_queue_state + 1;
                update_map_cell_flags_with_item_limit(actor->unk_24.at00.v, actor->unk_24.at01.v,
                              (movement->flags1C & 0x2000) ? 0x300 : 0x3000);
                {
                    s32 step_offset;
                    u8 *x_steps;
                    step_offset = (movement->facing >> 8) & 0xE;
                    x_steps = (u8 *)dir_step_x;
                    x_steps += step_offset;
                    actor->unk_24.at00.v = actor->unk_24.at00.v + *x_steps;
                    {
                        u8 *y_steps = (u8 *)dir_step_y;
                        actor->unk_24.at01.v = actor->unk_24.at01.v +
                                             *(u8 *)((unsigned long)step_offset + (unsigned long)y_steps);
                    }
                }
                cycle_map_cell_flags(actor->unk_24.at00.v, actor->unk_24.at01.v,
                              (movement->flags1C & 0x2000) ? 0x300 : 0x3000);
                break;
            }
            if (move_index == 0 && reference_tile_position_alias != actor->unk_24.at00u.v) {
                if (check_entity_relation(movement, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
        }
    }

    if (move_index >= 8) {
        movement->movement_queue_state &= 0x7F;
        movement->action_flags &= 0x7FFF;
        update_actor_status_and_mp(movement);
        return;
    }
    {
        movement->action_flags &= 0x7FFF;
        body->route_room = *(u8 *)&actor->unk_26;
        movement->pending_turn_updates = movement->pending_turn_updates - 1;
        g_dungeon_status.activity_counts.parts.pending_movement_count = ((u16)g_dungeon_status.activity_counts.parts.pending_movement_count) + 1;
    }
    if (movement->pending_turn_updates == 0) {
        movement->movement_queue_state &= 0x7F;
        return;
    }
    move_index = sample_terrain_surface_height((actor->unk_24.at00.v << 6) | 0x20,
                        (actor->unk_24.at01.v << 6) | 0x20,
                        (s16)(movement->ground_height - 0x20));
    if (move_index < 0x200) {
        movement->ground_height = move_index;
    }
    return;
}
