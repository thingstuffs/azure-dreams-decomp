#include "dungeon/level/tile.h"
#include "dungeon/effect/screen.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor/lifecycle.h"
#include "dungeon/monster/troll.h"
#include "shared/entity.h"
#include "dungeon/item.h"
/* Troll path movement, move eligibility checks, and directional animation setup. */
#include "dungeon/monster/troll/advance_actor_stored_path.h"
#include "shared/tile_object.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/effect.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state.h"

/* Advances the actor along its stored path and updates its movement state. */
void advance_troll_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 next_x;
    s32 next_y;
    s32 cell_flags;
    s16 heading;
    s32 x;
    s32 y;
    s32 move_kind;
    s32 path_length;
    unsigned long direction_addr;
    u8 *frame;
    u8 *direction_table;
    u8 *current_table;

    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }
    path_length = actor->movement_queue_state;
    if (!(actor->action_param < path_length)) {
        return;
    }

    move_kind = actor->carried_item.subtype;
    switch (move_kind) {
    case TROLL_SWORD_THIRD:
        current_table = sprite->frameTable;
        direction_table = troll_stored_path_frames;
    if (current_table != direction_table) {
        sprite->frameTable = direction_table;
        direction_addr =
            VIEW_DIRECTION(actor->facing);
        frame = direction_addr + direction_table;
        select_sprite_entry(sprite, *frame, 0);
    }
        break;
    case TROLL_SWORD_FIRST:
        current_table = sprite->frameTable;
        direction_table = troll_frame_set;
    if (current_table != direction_table) {
        sprite->frameTable = direction_table;
        direction_addr =
            VIEW_DIRECTION(actor->facing);
        frame = direction_addr + direction_table;
        select_sprite_entry(sprite, *frame, 0);
    }
        break;
    case TROLL_SWORD_SECOND:
        current_table = sprite->frameTable;
        direction_table = troll_frame_set_4;
    if (current_table != direction_table) {
        sprite->frameTable = direction_table;
        direction_addr =
            VIEW_DIRECTION(actor->facing);
        frame = direction_addr + direction_table;
        select_sprite_entry(sprite, *frame, 0);
    }
        break;
    default:
        break;
    }

    x = sprite->tile_x;
    y = sprite->tile_y;
    cell_flags = (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK;
    update_map_cell_flags_with_item_limit(x, y, cell_flags);
    heading = get_rounded_facing_and_rounding_flag(x, y,
        actor->path_x[actor->action_param],
        actor->path_y[actor->action_param],
        &body->action_state_flags);
    x = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);
    sprite->tile_x = actor->path_x[actor->action_param];
    cell_flags = TILE_OTHER_SIDE_COUNT_MASK;
    sprite->tile_y = actor->path_y[actor->action_param];
    actor->action_param++;
    next_x = sprite->tile_x;
    next_y = sprite->tile_y;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        cell_flags = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    cycle_map_cell_flags(next_x, next_y, cell_flags);
    actor->facing = heading;
    if (x == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
        reset_troll_facing_animation(body, position, sprite, actor);
        body->action_callback.handler = 0;
    } else {
        body->action_id = ACTOR_STATE_WALK;
        body->action_callback.handler = 0;
    }
    actor->flags1C |= ACTOR_REFRESH_GROUND;
    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    x = actor->movement_queue_state;
    if (x > 0) {
        body->action_timer = 8 / x;
    }
}

/*
 * Chooses Troll's next clear step toward an actor or player-relative tile, records its path, and
 * updates occupancy and height.
 */
void choose_troll_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 near_target;
    s32 attempt;
    s32 target_nearby = 0;
    u32 state_flags;
    u32 actor_flags;
    s32 direction_offset;
    s32 base_angle;
    s16 move_angle;
    ActorRecord *found_target;
    SpriteFrameState *object;

    state_flags = g_dungeon_status.flags;
    near_target = 0;

    if ((state_flags & TURN_ACTORS_DONE) || ((s8)actor->movement_queue_state >= 0)) {
        if ((actor->ai_mode >= 2) ||
            (try_begin_troll_attack(body, position, sprite, actor) == 0)) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (g_dungeon_status.active_actor != actor) {
            return;
        }
        actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        return;
    }
    if (!(state_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            found_target = find_adjacent_actor(actor, sprite->tile_x,
                sprite->tile_y);
            if (found_target != NULL) {
                object = NODE_HEADER(found_target)->sprite;
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    object->tile_x, object->tile_y, &body->action_state_flags);
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            if (!(actor->flags14 & ACTOR_CONFUSION_ROLLED)) {
                actor->flags14 |= ACTOR_CONFUSION_ROLLED;
                actor->facing += (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->facing) != NULL) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s32 direction;
                u16 target_x;
                u16 target_y;
                s16 new_angle;
                SpriteFrameState *target;

                target = &reference_tile_object;
                direction = (actor->approach_direction +
                             (primary_actor_record->facing >> 9)) & 7;
                target_x = target->tile_x +
                           dir_step_x[direction];
                target_y = target->tile_y +
                           dir_step_y[direction];
                if ((sprite->tile_x == target_x) &&
                    (sprite->tile_y == target_y)) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                new_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y,
                                          target_x, target_y, &body->action_state_flags);
                actor->facing = new_angle;
                if (check_movement_clearance_and_height(new_angle, sprite, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &body->action_state_flags);
                }

                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    near_target = 1;
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
        }
    } else {
        if (sprite->room_index >= 0 && (dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
        } else if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            found_target = probe_directional_neighbor(actor, sprite->tile_x,
                sprite->tile_y,
                                  actor->facing);
            if ((found_target != NULL) && (found_target->flags1C & ACTOR_PLAYER_SIDE) &&
                (get_actor_height_difference(found_target, actor) < 0x81) &&
                (check_diagonal_side_height((actor->facing >> 9) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                    actor->ground_height - HEIGHT_STEP) != 0)) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (actor->flags1C & ACTOR_PLAYER_AWARE) {
                SpriteFrameState *target = &reference_tile_object;
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    target->tile_x, target->tile_y, &body->action_state_flags);
                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y, target->tile_x,
                    target->tile_y) != 0) {
                    if (get_actor_height_difference(primary_actor_record, actor) < 0x81) {
                        if (check_diagonal_side_height((actor->facing >> 9) & 0xFFFF, sprite->tile_x,
                            sprite->tile_y,
                                actor->ground_height - HEIGHT_STEP) != 0) {
                            actor->movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                    }
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
            }
        }
    }

    for (attempt = 0; attempt < 8; attempt++) {
        base_angle = actor->facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            s32 angle_delta = actor_turn_angle_offsets[attempt];

            move_angle = base_angle - angle_delta;
        } else {
            s32 angle_delta = actor_turn_angle_offsets[attempt];

            move_angle = base_angle + angle_delta;
        }
        if (check_movement_clearance_and_height(move_angle, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            if (attempt >= 3) {
                target_nearby = near_target;

                if (target_nearby) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
            actor->facing = move_angle;
            actor->path_x[actor->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor->path_y[actor->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor->movement_queue_state++;
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                          (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            direction_offset = FACING_DIRECTION(actor->facing);
            sprite->tile_x += dir_step_x[direction_offset];
            sprite->tile_y += dir_step_y[direction_offset];
            cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }
        if (attempt == 0) {
            if ((reference_tile_object.tile_x != sprite->tile_x || reference_tile_object.tile_y != sprite->tile_y)
                &&
                (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0)) {
                return;
            }
        }
    }
    if (attempt >= 8) {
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
    attempt = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                      actor->ground_height - HEIGHT_STEP);
    if (attempt < TERRAIN_NO_FLOOR) {
        actor->ground_height = attempt;
    }
}

/* Reset display state and apply the kind-specific directional entry when its table changes. */
void reset_troll_facing_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *display, ActorRecord *entity) {
    s32 kind;
    u8 *direction_table;
    u8 *previous_table;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    kind = entity->carried_item.subtype;
    switch (kind) {
    case TROLL_SWORD_THIRD:
        direction_table = troll_form_13_reset_direction_frames;
        previous_table = display->frameTable;
        if (previous_table == direction_table) {
            return;
        }
        display->frameTable = direction_table;
        select_sprite_entry(display,
                      direction_table[VIEW_DIRECTION(entity->facing)],
                      0);
        return;
    case TROLL_SWORD_FIRST:
        direction_table = troll_form_14_reset_direction_frames;
        previous_table = display->frameTable;
        if (previous_table == direction_table) {
            return;
        }
        display->frameTable = direction_table;
        select_sprite_entry(display,
                      direction_table[VIEW_DIRECTION(entity->facing)],
                      0);
        return;
    case TROLL_SWORD_SECOND:
        direction_table = troll_ranged_form_reset_direction_frames;
        previous_table = display->frameTable;
        if (previous_table == direction_table) {
            return;
        }
        display->frameTable = direction_table;
        select_sprite_entry(display,
                      direction_table[VIEW_DIRECTION(entity->facing)],
                      0);
    }
}

/* Initializes an actor action and resolves its target and chained effects. */
s16 try_begin_troll_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *initial_target;
    s32 result = 0;
    s32 range_left;
    s32 next_x;
    s32 next_y;
    u8 origin_x;
    u8 origin_y;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    initial_target = probe_directional_neighbor(actor, sprite->tile_x,
                            sprite->tile_y,
                            actor->facing);
    if (check_entity_interaction_compatibility(actor, initial_target) == 0) {
        return 0;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) &&
        (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    if ((u16)(-get_actor_height_difference(initial_target, actor) + 0x40) >= 0x81) {
        return result;
    }

    result = 1;
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    body->action_phase = 0;
    body->action_callback.handler = 0;
    body->action_id = ACTOR_STATE_ATTACK;

    switch (actor->carried_item.subtype) {
    case TROLL_SWORD_THIRD:
        actor->accuracy = 0x78;
        actor->attack_bonus = 8;
        break;
    case TROLL_SWORD_FIRST:
        actor->accuracy = 0x70;
        actor->attack_bonus = 2;
        break;
    case TROLL_SWORD_SECOND:
        actor->accuracy = 0x74;
        actor->attack_bonus = result;
        break;
    }

    actor->pending_turn_updates--;
    if (actor->carried_item.subtype == TROLL_SWORD_SECOND) {
        u32 direction;


        actor->target =
            scan_actor_along_heading(actor, sprite->tile_x,
                          sprite->tile_y, actor->facing, 10);
        body->tail.scratch.troll.unk_AC = 0;
        if (actor->target != 0) {
            s16 target_distance = get_tile_chebyshev_distance(
                NODE_HEADER(actor->target)->sprite, sprite);
            body->tail.scratch.troll.travel_steps = target_distance;
            prepare_directional_attack(actor, sprite, actor->facing, target_distance,
                          actor->target);

            if (actor->flags14 & ACTOR_ATTACK_MISSED) {
                range_left = 10;
                origin_x = sprite->tile_x;
                origin_y = sprite->tile_y;

loop:
                next_x = actor->target_tile_x;
                next_y = actor->target_tile_y;
                resolve_attack_damage_and_effects(actor, sprite, actor->facing,
                              body->tail.scratch.troll.travel_steps);
                range_left -= body->tail.scratch.troll.travel_steps;
                if (range_left != 0) {
                    sprite->tile_x = next_x;
                    sprite->tile_y = next_y;
                    actor->target =
                        scan_actor_along_heading(actor, sprite->tile_x,
                                      sprite->tile_y,
                                      actor->facing, range_left);
                    if (actor->target != 0) {
                        s16 retry_target_distance;

                        sprite->tile_x = origin_x;
                        sprite->tile_y = origin_y;
                        retry_target_distance = get_tile_chebyshev_distance(
                            NODE_HEADER(actor->target)->sprite, sprite);
                        body->tail.scratch.troll.travel_steps = retry_target_distance;
                        prepare_directional_attack(actor, sprite, actor->facing, retry_target_distance,
                                      actor->target);
                        if (actor->flags14 & ACTOR_ATTACK_MISSED) {
                            goto loop;
                        }
                    } else {
                        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
                        body->tail.scratch.troll.travel_steps = 1;
                    }
                }
                sprite->tile_x = origin_x;
                sprite->tile_y = origin_y;
            }
        } else {
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
            body->tail.scratch.troll.travel_steps = 1;
        }

        direction = FACING_DIRECTION(actor->movement_facing);
        setup_object_within_planar_range(
            NODE_HEADER(actor),
            (sprite->tile_x << 6) +
                ((s16)direction_x_offsets[direction] >> 1) + 0x20,
            (sprite->tile_y << 6) +
                ((s16)direction_y_offsets[direction] >> 1) + 0x20,
            actor->ground_height, 8, 0x300);
    } else {
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        body->tail.scratch.troll.travel_steps = 1;
    }

    return result;
}

/* Resolves action targets, updates the actor position, and sets the follow-up state. */
void begin_troll_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 remaining_steps;
    s32 next_x;
    s32 next_y;
    u32 saved_x;
    u32 saved_y;
    s32 action_state;
    u8 state_param;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }

    if (try_claim_dungeon_action_slot(actor) != 0) {
        return;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return;
    }

    body->action_callback.handler = 0;
    body->action_id = ACTOR_STATE_ATTACK;
    body->action_phase = 0;
    actor->pending_turn_updates--;

    if (actor->carried_item.subtype == TROLL_SWORD_SECOND) {
        u32 direction;

        actor->target =
            scan_actor_along_heading(actor, sprite->tile_x,
                          sprite->tile_y, actor->facing, 10);
        body->tail.scratch.troll.unk_AC = 0;
        if (actor->target != 0) {
            s16 travel_steps = get_tile_chebyshev_distance(
                NODE_HEADER(actor->target)->sprite, sprite);
            body->tail.scratch.troll.travel_steps = travel_steps;
            prepare_directional_attack(actor, sprite, actor->facing, travel_steps,
                          actor->target);

            if (actor->flags14 & ACTOR_ATTACK_MISSED) {
                remaining_steps = 10;
                saved_x = sprite->tile_x;
                saved_y = sprite->tile_y;

loop:
                next_x = actor->target_tile_x;
                next_y = actor->target_tile_y;
                resolve_attack_damage_and_effects(actor, sprite, actor->facing,
                              body->tail.scratch.troll.travel_steps);
                remaining_steps -= body->tail.scratch.troll.travel_steps;
                if (remaining_steps != 0) {
                    sprite->tile_x = next_x;
                    sprite->tile_y = next_y;
                    actor->target =
                        scan_actor_along_heading(actor, sprite->tile_x,
                                      sprite->tile_y,
                                      actor->facing, remaining_steps);
                    if (actor->target != 0) {
                        s16 retry_travel_steps;

                        sprite->tile_x = saved_x;
                        sprite->tile_y = saved_y;
                        retry_travel_steps = get_tile_chebyshev_distance(
                            NODE_HEADER(actor->target)->sprite, sprite);
                        body->tail.scratch.troll.travel_steps = retry_travel_steps;
                        prepare_directional_attack(actor, sprite, actor->facing, retry_travel_steps,
                                      actor->target);
                        if (actor->flags14 & ACTOR_ATTACK_MISSED) {
                            goto loop;
                        }
                    } else {
                        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
                        body->tail.scratch.troll.travel_steps = 1;
                    }
                }

                sprite->tile_x = saved_x;
                sprite->tile_y = saved_y;
            }
        } else {
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
            body->tail.scratch.troll.travel_steps = 1;
        }

        direction = FACING_DIRECTION(actor->movement_facing);
        setup_object_within_planar_range(
            NODE_HEADER(actor),
            (sprite->tile_x << 6) +
                ((s16)direction_x_offsets[direction] >> 1) + 0x20,
            (sprite->tile_y << 6) +
                ((s16)direction_y_offsets[direction] >> 1) + 0x20,
            actor->ground_height, 8, 0x300);
    } else {
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        body->tail.scratch.troll.travel_steps = 1;
    }

    action_state = actor->carried_item.subtype;
    switch (action_state) {
    case TROLL_SWORD_THIRD:
        actor->accuracy = 0x78;
        state_param = 8;
        break;
    case TROLL_SWORD_FIRST:
        actor->accuracy = 0x70;
        state_param = 2;
        break;
    case TROLL_SWORD_SECOND:
        actor->accuracy = 0x74;
        state_param = 1;
        break;
    default:
        return;
    }
    actor->attack_bonus = state_param;

}
