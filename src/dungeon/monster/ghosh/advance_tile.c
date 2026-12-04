#include "shared/object_node.h"
/* Ghosh tile stepping and staged actor movement. */
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/dungeon_moving_views.h"
#include "shared/actor_status.h"
#include "dungeon/level.h"
#include "dungeon/item/state.h"
#include "dungeon/monster/ghosh.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

s32 check_movement_clearance_and_height(s32, void *, void *, s32);
s16 test_neighbor_position_relation(s32 src_x, s32 src_y, s32 dst_x, s32 dst_y);
void *find_adjacent_actor(ActorRecord *entity, u16 x, u16 y);
s32 probe_directional_neighbor(void *, s32, s32, s32); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
#include "dungeon/item/position.h"
s32 select_actor_route_target(struct SpriteFrameState *sprite, s32 kind, struct ActorRecord *actor, u16 *out);
#include "dungeon/actor/state.h"

extern TileObject D_80082E80_b __asm__("D_80082E80");

/* Adds the indexed byte from the direction table to the tile coordinate and returns the low byte. */
static __inline__ u8 advance_tile(u8 tile, const u8 * table, u16 index)
{
    return tile + *(const u8 *)((u32)index + (unsigned long)table);
}

/* Choose a movement heading, advance the actor, and update its movement state. */
void advance_boss_actor_movement_state(ActorRecord *move_state, void *unused, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectNodeHeader *previous_node;
    void *previous_body;
    ActorRecord *previous_actor;
    s32 tile_mask;
    register s16 *turn_offsets;
    s32 y_address;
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
    u8 *x_offsets;
    ActorRecord *target;
    SpriteFrameState *target_position;

    limit_turns = 0;
    if ((g_dungeon_status.flags & 0x4000) || ((s8)actor->movement_queue_state >= 0)) {
        update_actor_status_and_mp(actor);
        return;
    }
    if (g_dungeon_status.flags & 0x2000) {
        update_actor_proximity_flag(sprite, actor, 3, 6, &move_state->route_room);
        move_flags = actor->flags1C;
        if (move_flags & 0x410) {
            if (move_flags & 0x400) {
                target = find_adjacent_actor(actor, sprite->tile_x,
                    sprite->tile_y);
                if (target != 0) {
                    target_position = NODE_HEADER(target)->sprite;
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, target_position->tile_x, target_position->tile_y,
                        &move_state->action_state_flags);
                    actor->movement_queue_state &= 0x7F;
                    return;
                }
                move_result = actor->flags14;
                if (!(move_result & 0x80000000)) {
                    move_result |= 0x80000000;
                    actor->flags14 = move_result;
                    actor->facing += (generate_random_value() & 7) << 9;
                }
            } else {
                move_result = probe_directional_neighbor(actor, sprite->tile_x,
                    sprite->tile_y, actor->facing);
                if (move_result != 0) {
                    actor->movement_queue_state &= 0x7F;
                    return;
                }
            }
        } else {
            if (!(actor->action_flags & 0x8000)) {
                if (move_flags & 0x20000) {
                    ActorRecord **heading_ref = &primary_actor_record;
                    TileObject *position_base = &reference_tile_object;
                    ActorRecord *heading_base;
                    u8 *x_table_base;
                    s32 dir_index;

                    x_table_base = ((u8 *)dir_step_x);
                    heading_base = *heading_ref;
                    dir_index = ((actor->approach_direction + ((s32) ((u16)heading_base->facing
                        << 0x10) >> 0x19)) & 7) * 2;
                    target_x = position_base->tile_position.parts.tile_x + *(u16 *)(x_table_base + dir_index);
                    target_y = reference_tile_object.tile_position.parts.tile_y + (u16)dir_step_y[dir_index >> 1];
                    if ((sprite->tile_x != ((u32)target_x & 0xFFFFU))
                        || (sprite->tile_y != ((u32)target_y & 0xFFFFU))) {
                        heading_state = &move_state->action_state_flags;
                        target_heading = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                            sprite->tile_y, (s16) target_x, (s16) target_y,
                            heading_state);
                        actor->facing = target_heading;
                        if ((check_movement_clearance_and_height(target_heading, sprite, actor, 0x20) << 0x10) <= 0) {
                            actor->facing =
                                get_rounded_facing_and_rounding_flag(sprite->tile_x,
                                sprite->tile_y, D_80082E80_b.tile_position.parts.tile_x, D_80082E80_b.tile_position.parts.tile_y,
                                heading_state);
                        }
                        move_result = test_neighbor_position_relation(sprite->tile_x,
                            sprite->tile_y, D_80082E80_b.tile_position.parts.tile_x, D_80082E80_b.tile_position.parts.tile_y);
                        if ((move_result << 0x10) != 0) {
                            limit_turns = 1;
                        }
                    } else {
                        actor->movement_queue_state &= 0x7F;
                        return;
                    }
                } else {
                    select_actor_route_target(sprite, move_state->route_room, actor,
                        &move_state->action_state_flags);
                }
            }
        }
        turn_index = 0;
        x_offsets = ((u8 *)dir_step_x);
        turn_offsets = actor_turn_angle_offsets;
        do {
            heading = actor->facing;
            if (move_state->action_state_flags & 2) {
                move_result = *turn_offsets;
                trial_heading = heading - move_result;
            } else {
                move_result = *turn_offsets;
                trial_heading = heading + move_result;
            }
            if ((check_movement_clearance_and_height(trial_heading, sprite, actor, 0x20) << 0x10) > 0) {
                if (turn_index >= 3) {
                    move_result = limit_turns;
                    if (move_result != 0) {
                        actor->movement_queue_state &= 0x7F;
                        return;
                    }
                }
                {
                    actor->facing = trial_heading;
                    actor->path_x[actor->movement_queue_state & 0x7F] =
                        (u8) sprite->tile_x;
                    actor->path_y[actor->movement_queue_state & 0x7F] =
                        (u8) sprite->tile_y;
                    actor->movement_queue_state++;
                    update_map_cell_flags_with_item_limit(sprite->tile_x,
                        sprite->tile_y,
                                  (actor->flags1C & 0x2000) ? 0x300 : 0x3000);
                    step_coord = ((u16) actor->facing >> 8) & 0xE;
                    sprite->tile_x =
                        advance_tile(sprite->tile_x, x_offsets, step_coord);
                    y_address = step_coord + (s32)((u8 *)dir_step_y);
                    sprite->tile_y =
                        advance_tile(sprite->tile_y, (u8 *)y_address, 0);
                    step_coord = sprite->tile_x;
                    tile_y = sprite->tile_y;
                    if (actor->flags1C & 0x2000) {
                        tile_mask = 0x300;
                    } else {
                        tile_mask = 0x3000;
                    }
                    cycle_map_cell_flags(step_coord, tile_y, tile_mask);
                    break;
                }
            }
            if ((turn_index != 0) || ((reference_tile_object.tile_position.parts.tile_x == sprite->tile_x && reference_tile_object.tile_position.parts.tile_y == sprite->tile_y))
                || ((check_entity_relation(actor, (previous_node = primary_actor_record->previous_actor_header,
                    previous_body = NODE_BODY(previous_node), previous_actor = previous_body)) << 0x10) == 0)) {
                turn_index += 1;
                turn_offsets += 1;
            } else {
                return;
            }
        } while (turn_index < 8);
        move_result = turn_index < 8;
        if (move_result == 0) {
            actor->movement_queue_state &= 0x7F;
            actor->action_flags = (u16) (actor->action_flags & 0x7FFF);
            update_actor_status_and_mp(actor);
            return;
        }
        actor->action_flags = (u16) (actor->action_flags & 0x7FFF);
        move_state->route_room =  sprite->room_index;
        actor->pending_turn_updates = (u8) (actor->pending_turn_updates - 1);
        g_dungeon_status.activity_counts.parts.pending_movement_count = (u16) (((u16)g_dungeon_status.activity_counts.parts.pending_movement_count) + 1);
        if (((s8)actor->pending_turn_updates) == 0) {
            actor->movement_queue_state &= 0x7F;
            return;
        }
        turn_index = (s16) sample_terrain_surface_height((sprite->tile_x << 6) | 0x20,
            (sprite->tile_y << 6) | 0x20,
            actor->ground_height - 0x20);
        if (turn_index < 0x200) {
            actor->ground_height = turn_index;
        }
    }
}
