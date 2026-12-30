#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/maximum.h"
#include "dungeon/actor/effect.h"
#include "shared/item_ids.h"
#include "sdk/libc.h"
#include "dungeon/monster/action_entries.h"
#include "dungeon/monster/dragon/transition_effect.h"

static __inline__ s32 egg_axis_distance(s32 tile, u16 target) {
    return abs(tile - target);
}

/* Two or more tiles from the egg, head for it. Nearer, turn at random.
 * Reads both tiles. Sets the facing and either the rounding flag or the random seed. */
#define CHOOSE_EGG_HEADING(body, sprite, actor, x, y) { \
    if (egg_axis_distance((sprite)->tile_x, (x)) >= 2 || \
        egg_axis_distance((sprite)->tile_y, (y)) >= 2) { \
        (actor)->creature.facing = heading_to_tile((body), (sprite), (x), (y)); \
    } else { \
        (actor)->creature.facing = (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT; \
    } \
}

/* The targets are signed here, and the test takes them as unsigned halfwords. */
static __inline__ s32 same_tile_coordinate(u8 tile, u16 target) {
    return tile == target;
}

/* If nothing takes priority, a wild Maximum aims for the nearest egg in its room when unaware
 * of the player or blocked diagonally beside a player within the drop limit. Within one tile
 * of the egg it turns at random. */
void choose_maximum_move(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 target_x, target_y;
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: Whether an egg was found, then the turn, then the floor height. A second local compiles to other code. */
    s16 found_turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_monster_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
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

                target_x = reference_tile_object.tile_x + dir_step_x[direction];
                target_y = reference_tile_object.tile_y + dir_step_y[direction];
                if (same_tile_coordinate(sprite->tile_x, target_x) &&
                    same_tile_coordinate(sprite->tile_y, target_y)) {
                    close_path_choice(actor);
                    return;
                }

                if (approach_formation(body, sprite, actor, target_x, target_y)) {
                    limit_detour = 1;
                }
            } else {
                choose_route_heading(body, sprite, actor);
            }
        }
    } else {
        found_turn_or_height = find_nearest_floor_item_in_room(sprite, ITEM_KIND_EGG,
                                                               &target_x, &target_y);

        if (sprite->room_index >= 0 && has_holy_beam(sprite->room_index)) {
            /* Holy Beam takes priority even with an action pending. */
            choose_route_heading(body, sprite, actor);
        } else if (!action_pending(actor)) {
            /* Check the current facing before turning toward the player. */
            neighbor = actor_ahead(actor, sprite);
            if (neighbor != NULL && (neighbor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
                within_drop_limit(neighbor, actor) &&
                side_heights_clear(actor, sprite)) {
                close_path_choice(actor);
                return;
            }

            if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                face_player(body, sprite, actor);
                if (beside_player(sprite) &&
                    within_drop_limit(primary_actor_record, actor)) {
                    if (side_heights_clear(actor, sprite)) {
                        close_path_choice(actor);
                        return;
                    }

                    /* A blocked diagonal to the player leaves the egg as a fallback. */
                    if (found_turn_or_height) {
                        CHOOSE_EGG_HEADING(body, sprite, actor, target_x, target_y);
                    }
                }
            } else if (found_turn_or_height) {
                CHOOSE_EGG_HEADING(body, sprite, actor, target_x, target_y);
            } else {
                choose_route_heading(body, sprite, actor);
            }
        }
    }

    for (found_turn_or_height = 0; found_turn_or_height < DIRECTION_COUNT;
         found_turn_or_height++) {
        s32 heading = actor->creature.facing;
        s16 trial_angle;

        if (rounded_up(body)) {
            trial_angle = heading - heading_offset(found_turn_or_height);
        } else {
            trial_angle = heading + heading_offset(found_turn_or_height);
        }

        if (step_clearance(trial_angle, sprite, actor) > MOVE_BLOCKED) {
            if (found_turn_or_height >= NEAR_PLAYER_OPTIONS && limit_detour) {
                close_path_choice(actor);
                return;
            }
            queue_step(actor, sprite, trial_angle);
            break;
        }

        /* A deferred actor keeps its path open. */
        if (found_turn_or_height == 0 && off_player_tile(sprite) &&
            try_defer_path_choice(actor)) {
            return;
        }
    }

    if (found_turn_or_height >= DIRECTION_COUNT) {
        finish_blocked_path(actor);
    } else if (spend_path_step(body, sprite, actor) == 0) {
        close_path_choice(actor);
    } else {
        found_turn_or_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                             actor->creature.ground_height - HEIGHT_STEP);
        update_path_height(actor, found_turn_or_height);
    }
}
