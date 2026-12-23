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
#include "dungeon/monster/nyuel.h"
#include "dungeon/item.h"
#include "dungeon/item/state.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

extern s16 check_movement_clearance_and_height(s16, void *, void *, s16);
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/actor_target.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_flags.h"

/* Updates actor movement, recording the path and refreshing the tile position and height. */
void update_actor_movement_and_tile_position(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *state = &g_dungeon_status;
    s32 actor_flags;
    s32 base_angle;
    s32 random_turn;
    s16 limit_turn;
    s16 turn_index;
    s16 angle;
    u16 state_flags;
    ActorRecord *target_record;
    SpriteFrameState *target_tile;
    state_flags = state->flags;
    limit_turn = 0;
    if ((state_flags & TURN_ACTORS_DONE) || (s8)actor->movement_queue_state >= 0) {
        if (actor->ai_mode >= 2 || check_movement_and_initialize_action(body, position, sprite, actor) == 0) {
            update_actor_status_and_mp(actor);

            return;
        }
        if (state->active_actor == actor) {
            actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }

        return;
    }
    if (!(state_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            s32 actor_state;

            target_record = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
            if (target_record != 0) {
                target_tile = NODE_HEADER(target_record)->sprite;
                actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    target_tile->tile_x, target_tile->tile_y, &body->action_state_flags);
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            actor_state = actor->flags14;
            base_angle = 0x80000000;
            if (actor_state >= 0) {
                actor_state = base_angle | actor_state;
                actor->flags14 = actor_state;

                random_turn = generate_random_value();
                actor->facing = (actor->facing + ((random_turn & 7) << 9));
            }
        }
        else {
            if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->facing) != 0) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    }
    else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (!(actor_flags & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
            else {
                u16 next_angle;
                s32 direction = actor->approach_direction;
                s32 direction_offset;
                s32 target_x;
                s32 target_y;
                direction += primary_actor_record->facing >> 9;
                direction_offset = (direction & 7) * 2;
                target_x = reference_tile_object.tile_x + (u16)dir_step_x[direction_offset >> 1];
                target_y = reference_tile_object.tile_y + (u16)dir_step_y[direction_offset >> 1];
                if ((sprite->tile_x == (u16) target_x) && (sprite->tile_y == (u16) target_y)) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                next_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, target_x,
                    target_y, &body->action_state_flags);
                actor->facing = next_angle;
                if (check_movement_clearance_and_height(next_angle, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    SpriteFrameState *retry_goal = &reference_tile_object;
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                        retry_goal->tile_x, retry_goal->tile_y, &body->action_state_flags);
                }
                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                    reference_tile_object.tile_y) != 0) {
                    limit_turn = 1;
                }
            }
        }
    }
    else {
        s8 tile_kind = sprite->room_index;
        if ((tile_kind >= 0) && (dungeon_rooms[tile_kind].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        }
        else {
            if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
                target_record = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->facing);
                if (target_record != 0) {
                    if (target_record->flags1C & ACTOR_PLAYER_SIDE) {
                        if (get_actor_height_difference(target_record, actor) < 0x81) {
                            if (check_diagonal_side_height((actor->facing >> 9) & 0xFFFF, sprite->tile_x,
                                sprite->tile_y, actor->ground_height - HEIGHT_STEP) != 0) {
                                actor->movement_queue_state &= PATH_LENGTH_MASK;
                                return;
                            }
                        }
                    }
                }
            }
            if (!(actor->flags1C & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
            else {
                u16 *angle_flags = &body->action_state_flags;
                actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, angle_flags);
                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    if (get_actor_height_difference(primary_actor_record, actor) < 0x81) {
                        if (check_diagonal_side_height((actor->facing >> 9) & 0xFFFF, sprite->tile_x,
                            sprite->tile_y, actor->ground_height - HEIGHT_STEP) != 0) {
                            actor->movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                    }
                }
            }
        }
    }

    turn_index = 0;
    for (; turn_index < 8; turn_index++) {
        base_angle = actor->facing;

        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            base_angle -= actor_turn_angle_offsets[turn_index];
            angle = base_angle;
        }
        else {
            base_angle += actor_turn_angle_offsets[turn_index];
            angle = base_angle;
        }
        if (check_movement_clearance_and_height(angle, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            s32 direction;
            short *step_x;

            if (turn_index >= 3) {
                s32 turn_limited = limit_turn;
                if (turn_limited) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
            actor->facing = angle;
            actor->path_x[actor->movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_x;
            actor->path_y[actor->movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_y;
            actor->movement_queue_state++;
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE)
                ? (TILE_PLAYER_SIDE_COUNT_MASK) : (TILE_OTHER_SIDE_COUNT_MASK));
            direction = FACING_DIRECTION(actor->facing);
            step_x = dir_step_x;
            step_x += direction;
            sprite->tile_x += *step_x;
            sprite->tile_y += dir_step_y[direction];
            cycle_map_cell_flags(sprite->tile_x, sprite->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE)
                ? (TILE_PLAYER_SIDE_COUNT_MASK) : (TILE_OTHER_SIDE_COUNT_MASK));
            break;
        }
        if (turn_index == 0) {
            if (reference_tile_object.tile_x != sprite->tile_x || reference_tile_object.tile_y != sprite->tile_y) {
                if (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
        }

    }
    if (turn_index >= 8) {
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        update_actor_status_and_mp(actor);
        return;
    }

    actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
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
