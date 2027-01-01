/* Troll chooses its path, starts each step and prepares attacks with its sword, hammer or bow gun. */
#include "shared/item_ids.h"
#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/level/tile.h"
#include "dungeon/effect/screen.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor/lifecycle.h"
#include "dungeon/monster/troll.h"
#include "dungeon/monster/path_choice.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/monster/troll/troll_moves_and_attack.h"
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
#include "dungeon/level/terrain_surface_height_api.h"

/* Advances the actor along its stored path and updates its movement state. */
void advance_troll_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 next_x;
    s32 next_y;
    s32 cell_flags;
    s16 heading;
    s32 x;
    s32 y;
    s32 weapon_subtype;
    s32 path_length;
    unsigned long view_direction;
    u8 *frame;
    u8 *direction_table;
    u8 *current_table;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    path_length = actor->creature.movement_queue_state;
    if (actor->creature.action_param >= path_length) {
        return;
    }

    weapon_subtype = actor->creature.carried_item.subtype;
    switch (weapon_subtype) {
    case ITEM_TROLL_SWORD:
        current_table = sprite->frameTable;
        direction_table = troll_sword_move_direction_frames;
        if (current_table != direction_table) {
            sprite->frameTable = direction_table;
            view_direction =
                VIEW_DIRECTION(actor->creature.facing);
            frame = view_direction + direction_table;
            select_sprite_entry(sprite, *frame, 0);
        }
        break;
    case ITEM_HAMMER:
        current_table = sprite->frameTable;
        direction_table = troll_hammer_move_direction_frames;
        if (current_table != direction_table) {
            sprite->frameTable = direction_table;
            view_direction =
                VIEW_DIRECTION(actor->creature.facing);
            frame = view_direction + direction_table;
            select_sprite_entry(sprite, *frame, 0);
        }
        break;
    case ITEM_BOW_GUN:
        current_table = sprite->frameTable;
        direction_table = troll_bow_gun_move_direction_frames;
        if (current_table != direction_table) {
            sprite->frameTable = direction_table;
            view_direction =
                VIEW_DIRECTION(actor->creature.facing);
            frame = view_direction + direction_table;
            select_sprite_entry(sprite, *frame, 0);
        }
        break;
    default:
        break;
    }

    x = sprite->tile_x;
    y = sprite->tile_y;
    cell_flags =
        (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK;
    update_map_cell_flags_with_item_limit(x, y, cell_flags);
    heading = get_rounded_facing_and_rounding_flag(x, y,
                                                   actor->creature.path_x[actor->creature.action_param],
                                                   actor->creature.path_y[actor->creature.action_param],
                                                   &body->action_state_flags);
    x = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);
    sprite->tile_x = actor->creature.path_x[actor->creature.action_param];
    cell_flags = TILE_OTHER_SIDE_COUNT_MASK;
    sprite->tile_y = actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;
    next_x = sprite->tile_x;
    next_y = sprite->tile_y;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        cell_flags = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(next_x, next_y, cell_flags);
    actor->creature.facing = heading;
    if (x == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
        begin_troll_hop_to_tile(body, position, sprite, actor);
        body->action_callback.handler = NULL;
    } else {
        body->action_id = ACTOR_STATE_WALK;
        body->action_callback.handler = NULL;
    }
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    x = actor->creature.movement_queue_state;
    if (x > 0) {
        body->action_timer = 8 / x;
    }
}

/* Even with the Bow Gun, Troll needs a suitable actor on the next tile to attack from here.
 * A blind or confused Troll can attack its own side. */
void choose_troll_move(ActorRecord *body, ObjectPosition *position,
                       SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s32 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_troll_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            update_actor_status_and_mp(actor);
        } else {
            order_attack_if_active(actor);
        }
        return;
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    actor_flags = refresh_player_awareness(body, sprite, actor,
                                           NOTICE_RANGE_TILES, FORGET_RANGE_TILES);

    /* Confusion looks in all directions. Blindness alone only checks ahead. */
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            neighbor = adjacent_actor(actor, sprite);
            if (neighbor != NULL) {
                face_neighbor_and_stop(body, sprite, actor, neighbor);
                return;
            }
            roll_confused_turn(actor);
        } else if (actor_ahead(actor, sprite) != NULL) {
            close_path_choice(actor);
            return;
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!action_pending(actor)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s32 direction = formation_direction(actor);
                u16 formation_x = reference_tile_object.tile_x + dir_step_x[direction];
                u16 formation_y = reference_tile_object.tile_y + dir_step_y[direction];

                if (sprite->tile_x == formation_x && sprite->tile_y == formation_y) {
                    close_path_choice(actor);
                    return;
                }

                if (approach_formation(body, sprite, actor, formation_x, formation_y)) {
                    limit_detour = 1;
                }
            } else {
                choose_route_heading(body, sprite, actor);
            }
        }
    } else if (sprite->room_index >= 0 && has_holy_beam(sprite->room_index)) {
        /* Holy Beam takes priority even with an action pending. */
        choose_route_heading(body, sprite, actor);
    } else if (!action_pending(actor)) {
        /* Check the current facing before turning toward the player. */
        neighbor = actor_ahead(actor, sprite);
        if (neighbor != NULL && (neighbor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            within_drop_limit(neighbor, actor) && side_heights_clear(actor, sprite)) {
            close_path_choice(actor);
            return;
        }

        if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
            face_player(body, sprite, actor);
            if (beside_player(sprite) && within_drop_limit(primary_actor_record, actor) &&
                side_heights_clear(actor, sprite)) {
                close_path_choice(actor);
                return;
            }
        } else {
            choose_route_heading(body, sprite, actor);
        }
    }

    for (turn_or_height = 0; turn_or_height < DIRECTION_COUNT; turn_or_height++) {
        s32 heading = actor->creature.facing;
        s16 trial_angle;

        if (rounded_up(body)) {
            trial_angle = heading - heading_offset(turn_or_height);
        } else {
            trial_angle = heading + heading_offset(turn_or_height);
        }

        if (step_clearance(trial_angle, sprite, actor) > MOVE_BLOCKED) {
            if (turn_or_height >= NEAR_PLAYER_OPTIONS && limit_detour) {
                close_path_choice(actor);
                return;
            }
            queue_step(actor, sprite, trial_angle);
            break;
        }

        /* A deferred actor keeps its path open. */
        if (turn_or_height == 0 && off_player_tile(sprite) &&
            try_defer_path_choice(actor)) {
            return;
        }
    }

    if (turn_or_height >= DIRECTION_COUNT) {
        finish_blocked_path(actor);
    } else if (spend_path_step(body, sprite, actor) == 0) {
        close_path_choice(actor);
    } else {
        turn_or_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                       actor->creature.ground_height - HEIGHT_STEP);
        update_path_height(actor, turn_or_height);
    }
}

/* Start Troll's hop to a tile and give the sprite the frames for the carried weapon. */
void begin_troll_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 weapon_subtype;
    u8 *direction_table;
    u8 *previous_table;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    weapon_subtype = actor->creature.carried_item.subtype;
    switch (weapon_subtype) {
    case ITEM_TROLL_SWORD:
        direction_table = troll_sword_hop_start_direction_frames;
        previous_table = sprite->frameTable;
        if (previous_table == direction_table) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        return;
    case ITEM_HAMMER:
        direction_table = troll_hammer_hop_start_direction_frames;
        previous_table = sprite->frameTable;
        if (previous_table == direction_table) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        return;
    case ITEM_BOW_GUN:
        direction_table = troll_bow_gun_hop_start_direction_frames;
        previous_table = sprite->frameTable;
        if (previous_table == direction_table) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
    }
}

/* Starts Troll's attack when a foe within reach of height stands on the tile ahead (blind or confused: anyone), with
 * accuracy and bonus by weapon. A Bow Gun shot looks up to ten tiles ahead and after a miss flies on to further
 * actors. Returns 1 if it started, 0 if nobody suitable is on the tile ahead, -1 if Troll cannot act now. */
s16 try_troll_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *initial_target;
    s32 result = MONSTER_ATTACK_REJECTED;
    s32 range_left;
    s32 next_x;
    s32 next_y;
    u8 origin_x;
    u8 origin_y;

    close_path_choice(actor);
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    initial_target = probe_directional_neighbor(actor, sprite->tile_x,
                                                sprite->tile_y,
                                                actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, initial_target) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!action_pending(actor) &&
        (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if ((u16)(-get_actor_height_difference(initial_target, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return result;
    }

    result = MONSTER_ATTACK_STARTED;
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    body->action_phase = TROLL_ATTACK_BEGIN;
    body->action_callback.handler = NULL;
    body->action_id = ACTOR_STATE_ATTACK;

    switch (actor->creature.carried_item.subtype) {
    case ITEM_TROLL_SWORD:
        actor->creature.accuracy = 0x78;
        actor->creature.attack_bonus = 8;
        break;
    case ITEM_HAMMER:
        actor->creature.accuracy = 0x70;
        actor->creature.attack_bonus = 2;
        break;
    case ITEM_BOW_GUN:
        actor->creature.accuracy = 0x74;
        actor->creature.attack_bonus = result;
        break;
    }

    actor->creature.pending_turn_updates--;
    if (actor->creature.carried_item.subtype == ITEM_BOW_GUN) {
        u32 direction;

        actor->creature.target =
            scan_actor_along_heading(actor, sprite->tile_x,
                                     sprite->tile_y, actor->creature.facing, TROLL_BOW_GUN_RANGE);
        body->tail.scratch.troll.unk_AC = 0;
        if (actor->creature.target != NULL) {
            s16 target_distance = get_tile_chebyshev_distance(
                NODE_HEADER(actor->creature.target)->sprite, sprite);
            body->tail.scratch.troll.travel_steps = target_distance;
            prepare_directional_attack(actor, sprite, actor->creature.facing, target_distance,
                                       actor->creature.target);

            if (actor->creature.property_flags & ACTOR_ATTACK_MISSED) {
                range_left = TROLL_BOW_GUN_RANGE;
                origin_x = sprite->tile_x;
                origin_y = sprite->tile_y;

loop:
                next_x = actor->creature.target_tile_x;
                next_y = actor->creature.target_tile_y;
                resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing,
                                                  body->tail.scratch.troll.travel_steps);
                range_left -= body->tail.scratch.troll.travel_steps;
                if (range_left != 0) {
                    sprite->tile_x = next_x;
                    sprite->tile_y = next_y;
                    actor->creature.target =
                        scan_actor_along_heading(actor, sprite->tile_x,
                                                 sprite->tile_y,
                                                 actor->creature.facing, range_left);
                    if (actor->creature.target != NULL) {
                        s16 retry_target_distance;

                        sprite->tile_x = origin_x;
                        sprite->tile_y = origin_y;
                        retry_target_distance = get_tile_chebyshev_distance(
                            NODE_HEADER(actor->creature.target)->sprite, sprite);
                        body->tail.scratch.troll.travel_steps = retry_target_distance;
                        prepare_directional_attack(actor, sprite, actor->creature.facing, retry_target_distance,
                                                   actor->creature.target);
                        if (actor->creature.property_flags & ACTOR_ATTACK_MISSED) {
                            goto loop;
                        }
                    } else {
                        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
                        body->tail.scratch.troll.travel_steps = 1;
                    }
                }
                sprite->tile_x = origin_x;
                sprite->tile_y = origin_y;
            }
        } else {
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            body->tail.scratch.troll.travel_steps = 1;
        }

        direction = FACING_DIRECTION(actor->creature.movement_facing);
        start_camera_tracking_of_point_if_near(
            NODE_HEADER(actor),
            tile_origin(sprite->tile_x) +
                ((s16)direction_x_offsets[direction] >> 1) + TILE_SIZE / 2,
            tile_origin(sprite->tile_y) +
                ((s16)direction_y_offsets[direction] >> 1) + TILE_SIZE / 2,
            actor->creature.ground_height, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    } else {
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        body->tail.scratch.troll.travel_steps = 1;
    }

    return result;
}

/* Starts Troll's attack if it gets the action slot, with accuracy and bonus by weapon; a missed Bow Gun shot flies on
 * to further actors, up to 10 tiles. */
void begin_troll_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 remaining_steps;
    s32 next_x;
    s32 next_y;
    u32 saved_x;
    u32 saved_y;
    s32 weapon_subtype;
    u8 attack_bonus;

    close_path_choice(actor);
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

    body->action_callback.handler = NULL;
    body->action_id = ACTOR_STATE_ATTACK;
    body->action_phase = TROLL_ATTACK_BEGIN;
    actor->creature.pending_turn_updates--;

    if (actor->creature.carried_item.subtype == ITEM_BOW_GUN) {
        u32 direction;

        actor->creature.target =
            scan_actor_along_heading(actor, sprite->tile_x,
                                     sprite->tile_y, actor->creature.facing, TROLL_BOW_GUN_RANGE);
        body->tail.scratch.troll.unk_AC = 0;
        if (actor->creature.target != NULL) {
            s16 travel_steps = get_tile_chebyshev_distance(
                NODE_HEADER(actor->creature.target)->sprite, sprite);
            body->tail.scratch.troll.travel_steps = travel_steps;
            prepare_directional_attack(actor, sprite, actor->creature.facing, travel_steps,
                                       actor->creature.target);

            if (actor->creature.property_flags & ACTOR_ATTACK_MISSED) {
                remaining_steps = TROLL_BOW_GUN_RANGE;
                saved_x = sprite->tile_x;
                saved_y = sprite->tile_y;

loop:
                next_x = actor->creature.target_tile_x;
                next_y = actor->creature.target_tile_y;
                resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing,
                                                  body->tail.scratch.troll.travel_steps);
                remaining_steps -= body->tail.scratch.troll.travel_steps;
                if (remaining_steps != 0) {
                    sprite->tile_x = next_x;
                    sprite->tile_y = next_y;
                    actor->creature.target =
                        scan_actor_along_heading(actor, sprite->tile_x,
                                                 sprite->tile_y,
                                                 actor->creature.facing, remaining_steps);
                    if (actor->creature.target != NULL) {
                        s16 retry_travel_steps;

                        sprite->tile_x = saved_x;
                        sprite->tile_y = saved_y;
                        retry_travel_steps = get_tile_chebyshev_distance(
                            NODE_HEADER(actor->creature.target)->sprite, sprite);
                        body->tail.scratch.troll.travel_steps = retry_travel_steps;
                        prepare_directional_attack(actor, sprite, actor->creature.facing, retry_travel_steps,
                                                   actor->creature.target);
                        if (actor->creature.property_flags & ACTOR_ATTACK_MISSED) {
                            goto loop;
                        }
                    } else {
                        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
                        body->tail.scratch.troll.travel_steps = 1;
                    }
                }

                sprite->tile_x = saved_x;
                sprite->tile_y = saved_y;
            }
        } else {
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            body->tail.scratch.troll.travel_steps = 1;
        }

        direction = FACING_DIRECTION(actor->creature.movement_facing);
        start_camera_tracking_of_point_if_near(
            NODE_HEADER(actor),
            tile_origin(sprite->tile_x) +
                ((s16)direction_x_offsets[direction] >> 1) + TILE_SIZE / 2,
            tile_origin(sprite->tile_y) +
                ((s16)direction_y_offsets[direction] >> 1) + TILE_SIZE / 2,
            actor->creature.ground_height, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    } else {
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        body->tail.scratch.troll.travel_steps = 1;
    }

    weapon_subtype = actor->creature.carried_item.subtype;
    switch (weapon_subtype) {
    case ITEM_TROLL_SWORD:
        actor->creature.accuracy = 0x78;
        attack_bonus = 8;
        break;
    case ITEM_HAMMER:
        actor->creature.accuracy = 0x70;
        attack_bonus = 2;
        break;
    case ITEM_BOW_GUN:
        actor->creature.accuracy = 0x74;
        attack_bonus = 1;
        break;
    default:
        return;
    }
    actor->creature.attack_bonus = attack_bonus;
}
