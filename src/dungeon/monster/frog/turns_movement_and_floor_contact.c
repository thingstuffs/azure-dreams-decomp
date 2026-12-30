#include "engine/graphics/sprite_animation.h"
#include "dungeon/level/room_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor.h"
#include "dungeon/monster/frog/turns_movement_and_floor_contact.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile.h"

#include "shared/tile_object.h"
#include "dungeon/item.h"
#include "dungeon/actor/state.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/object.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/monster/path_choice.h"

/* Update entity callbacks, facing, movement, and floor contact. */
void update_frog_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler callback;
    ActorRecord *actor;
    s16 previous_turn_updates;
    s16 lookup_direction;
    s16 compare_direction;
    s16 floor_height;
    u16 sprite_flags;

    actor = entity;
    sprite->clut = 0;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback = entity->action_callback.handler;
        if (early_callback == update_frog_turn) {
            early_callback(entity, position, sprite, entity);
            return;
        }
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    previous_turn_updates = entity->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, position, sprite, entity) != 0) {
        return;
    }

    callback = entity->action_callback.handler;
    if (callback != NULL) {
        callback(entity, position, sprite, entity);
    }
    actor_contact_callbacks[entity->action_id](entity, position, sprite, entity);

    if (previous_turn_updates != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, position, sprite, entity);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        lookup_direction = VIEW_DIRECTION(entity->creature.facing);
        compare_direction = lookup_direction;
        if (entity->sprite_direction != compare_direction) {
            unsigned char **direction_table = sprite->frameTable;
            if (direction_table != NULL) {
                select_record_entry_and_value(sprite,
                                              direction_table[compare_direction],
                                              sprite->frame_index);
            }
            entity->sprite_direction = lookup_direction;
        }

        if (dir_sprite_flag[lookup_direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }

        if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }

        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    } else if (sprite_flags & SPRITE_ANIM_PAUSED) {
        sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
    } else {
        sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (entity->action_id == ACTOR_STATE_NO_OP) {
        s16 hop_timer;
        hop_timer = (--entity->action_work.parts.ticks);
        if (hop_timer == 2) {
            s32 hop_direction;
            entity->action_state_flags |= ACTION_ABILITY_ALLOWED;
            sprite->frameTable = actor_movement_frames;
            hop_direction = VIEW_DIRECTION(actor->creature.facing);
            select_record_entry_and_value(sprite, actor_movement_frames[hop_direction], 0);
        }

        if (entity->action_work.parts.ticks == 0) {
            position->velocity_z.v = WORLD_UNITS(-32);
        }

        if (entity->action_work.parts.ticks >= -7 && entity->action_work.parts.ticks <= 0) {
            position->velocity_z.v += WORLD_UNITS(4);
        } else {
            position->velocity_z.v = 0;
        }

        if (entity->action_work.parts.ticks < -7) {
            entity->action_state_flags &= (0xFFFF & ~ACTION_ABILITY_ALLOWED);
            entity->action_work.parts.ticks = (rand() & 0x3F) | 0x40;
        }
    } else {
        entity->action_state_flags &= (0xFFFF & ~ACTION_ABILITY_ALLOWED);
    }

    if (entity->action_state_flags & ACTION_NO_GRAVITY) {
        entity->fall_ticks = 0;
    } else {
        position->velocity_z.v +=
            (entity->fall_ticks * 5) << 14;
        entity->fall_ticks++;
    }
    entity->height_offset.value += position->velocity_z.v;

    if (!(entity->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                     actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            if (entity->height_offset.parts.high + actor->creature.ground_height < floor_height) {
                actor->creature.state_flags &= ~ACTOR_GROUNDED;
            } else if (floor_height >= actor->creature.ground_height) {
                entity->height_offset.value = 0;
                position->velocity_z.v = 0;
                actor->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
            } else {
                position->velocity_z.v = 0;
                actor->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
                entity->height_offset.parts.high = floor_height - actor->creature.ground_height;
            }

            if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
                actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                             tile_center(sprite->tile_y),
                                                             actor->creature.ground_height - HEIGHT_STEP);
                entity->height_offset.parts.high += actor->creature.ground_height - floor_height;
                actor->creature.ground_height = floor_height;
            }
        } else {
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
    }
    position->z.w.i =
        actor->creature.ground_height + entity->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}

/* An actor's waiting state: handles queued moves, sleep, pushes, lifting, level ups and its turn, and faces a player
 * next to it. */
void update_frog_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SpriteSourceEntry **anim_table;
    s8 room_index;
    u16 facing_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_actor_queued_path(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        void *current_table;

        begin_actor_out_of_mp(body, position, sprite, actor);
        current_table = sprite->frameTable;
        anim_table = actor_action_frames;
        if (current_table == anim_table) {
            return;
        }
    } else {

        if (actor->creature.state_flags & ACTOR_ASLEEP) {
            if (sprite->frameTable == actor_action_frames) {
                body->action_id = ACTOR_STATE_ASLEEP;
                body->action_phase = ACTOR_REST_WAIT;
                body->action_callback.handler = NULL;
                actor->creature.state_flags &= ~ACTOR_HOVERING;
                return;
            }
            if (try_begin_actor_sleep(body, position, sprite, NULL)) {
                return;
            }
        }

        if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
            if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (body->action_id != ACTOR_STATE_NO_OP) {

                anim_table = actor_action_frames;
                if (sprite->frameTable != anim_table) {
                    sprite->frameTable = anim_table;
                    select_record_entry_and_value(sprite,
                                                  anim_table[VIEW_DIRECTION(actor->creature.facing)],
                                                  0);
                }
                body->action_id = ACTOR_STATE_NO_OP;
            }

            body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL)) {
                    return;
                }
            }

            if (actor->creature.state_flags & ACTOR_LIFTED) {
                body->height_offset.value = 0;
                body->action_state_flags &= (0xFFFF & ~ACTION_ABILITY_ALLOWED);
                position->velocity_z.v = 0;
                /*
                 * BUG: Tumna leaves an already lifted familiar on Koh's tile. Restarting lift setup here
                 * clears Koh's occupancy; resume the attachment without clearing the tile.
                 * Found and documented by the Azure Dreams community
                 * (adrando.com/guide/bugs.html).
                 */
                begin_carried_actor_state(body, position, sprite, actor);
                update_carried_actor_until_set_down(body, position, sprite, actor);
                return;
            }

            if (can_entity_gain_level(actor) != 0) {
                apply_pending_actor_level_up(body, position, sprite, actor);
            }
        }

        room_index = find_active_room_at_tile(sprite->tile_x,
                                              sprite->tile_y);
        sprite->room_index = room_index;

        if (actor->creature.pending_turn_updates > 0) {
            if (actor->creature.state_flags & ACTOR_PARALYZED) {
                update_actor_status_and_mp(actor);
                return;
            }
            choose_frog_move(body, position, sprite, actor);
            return;
        }

        if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
            s32 room = room_index;

            if ((room < 0) ||
                !(dungeon_rooms[room].flags & ROOM_HOLY_BEAM)) {
                if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                    if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x,
                                                                  sprite->tile_y, reference_tile_object.tile_x,
                                                                  reference_tile_object.tile_y) != 0) {
                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y,
                            &facing_flags);
                    }
                }
            }
        }

        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            return;
        }
        if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
            return;
        }
        anim_table = actor_action_frames;
        if (sprite->frameTable == anim_table) {
            return;
        }
        if (body->action_state_flags & 1) {
            return;
        }
    }
    sprite->frameTable = anim_table;
    select_record_entry_and_value(sprite,
                                  anim_table[VIEW_DIRECTION(actor->creature.facing)],
                                  0);
}

/* Advance the actor along its queued path and update movement timing. */
void advance_actor_queued_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    void *anim_table;
    s32 tile_mask;
    s16 direction;
    s16 move_result;
    s16 old_x;
    s32 old_y;
    s32 step_count;

    if (((s8)actor->creature.movement_queue_state > 0) &&
        (actor->creature.movement_queue_state > actor->creature.action_param)) {
        s32 new_x;
        s32 new_y;

        anim_table = sprite->frameTable;
        if (anim_table != actor_movement_frames) {
            sprite->frameTable = actor_movement_frames;
            select_record_entry_and_value(sprite, actor_movement_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            select_record_entry_and_value(
                sprite,
                actor_movement_frames[VIEW_DIRECTION(actor->creature.facing)],
                0);
        }

        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

        direction = get_rounded_facing_and_rounding_flag(old_x, old_y,
                                                         actor->creature.path_x[actor->creature.action_param],
                                                         actor->creature.path_y[actor->creature.action_param],
                                                         &body->action_state_flags);
        move_result = check_movement_clearance_and_height(direction, sprite, actor, HEIGHT_STEP);

        sprite->tile_x = actor->creature.path_x[actor->creature.action_param];
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        sprite->tile_y = actor->creature.path_y[actor->creature.action_param];
        actor->creature.action_param++;

        new_x = sprite->tile_x;
        new_y = sprite->tile_y;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(new_x, new_y, tile_mask);

        actor->creature.facing = direction;
        if ((move_result == MOVE_UP) &&
            ((g_dungeon_status.flags & TURN_FAST) || (sprite->flags & SPRITE_OFFSCREEN))) {
            body->action_id = ACTOR_STATE_WALK;
        } else {
            begin_actor_hop_to_tile(body, position, sprite, actor);
        }
        body->action_callback.handler = NULL;
        actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        if (g_dungeon_status.flags & TURN_FAST) {
            body->action_timer = 0;
            return;
        }

        body->action_timer = 8;
        step_count = actor->creature.movement_queue_state;
        if (step_count > 0) {
            body->action_timer = 8 / step_count;
        }
    }
}

/* Moves an actor a step for each turn update it has, trying up to eight headings for a free tile and recording the
 * tiles left. */
void choose_frog_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                      ActorRecord *actor) {
    s32 target_y;
    s32 target_x;
    s16 candidate_heading;
    s32 heading_delta;
    s16 target_heading;
    s16 direction;
    s8 *room_cache;
    void *turn_flags;
    s32 flags_or_heading;
    s32 actor_flags;
    s32 target_direction;
    s16 limit_turn;
    s8 room_id;
    s16 turn_or_height;

    limit_turn = 0;
    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || ((s8)actor->creature.movement_queue_state >= 0)) {
        update_actor_status_and_mp(actor);
        return;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        room_cache = &body->route_room;
        update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, room_cache);
        flags_or_heading = actor->creature.state_flags;
        if (flags_or_heading & (ACTOR_CONFUSED | ACTOR_BLIND)) {
            if (flags_or_heading & ACTOR_CONFUSED) {
                s32 marked_flags = actor->creature.property_flags;
                if (marked_flags >= 0) {
                    flags_or_heading = ACTOR_CONFUSION_ROLLED;
                    marked_flags |= flags_or_heading;
                    actor->creature.property_flags = marked_flags;
                    actor->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
                }
            }
            goto init_loop;
        }
        if (((s8)actor->creature.movement_queue_state < 0) && (g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
            update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, room_cache);
            actor_flags = actor->creature.state_flags;
            if (actor_flags & ACTOR_PLAYER_SIDE) {
                if (actor_flags & ACTOR_PLAYER_AWARE) {

                    target_direction = (actor->creature.approach_direction +
                                        (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) &
                                       DIRECTION_MASK;
                    target_x = reference_tile_object_initial.tile_x + (u16)dir_step_x[target_direction];
                    target_y = reference_tile_object_initial.tile_y + (u16)dir_step_y[target_direction];
                    if ((sprite->tile_x != (target_x & 0xFFFF)) ||
                        (sprite->tile_y != (target_y & 0xFFFF))) {
                        turn_flags = &body->action_state_flags;
                        target_heading = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, target_x,
                                                                              target_y, turn_flags);
                        actor->creature.facing = target_heading;
                        if (check_movement_clearance_and_height(target_heading, sprite, actor, HEIGHT_STEP) <=
                            MOVE_BLOCKED) {
                            actor->creature.facing = get_rounded_facing_and_rounding_flag(
                                sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                reference_tile_object.tile_y, turn_flags);
                        }
                        if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                                                                      reference_tile_object.tile_x,
                                                                      reference_tile_object.tile_y) != 0) {
                            limit_turn = 1;
                        }
                        goto init_loop;
                    }
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            } else {
                room_id = sprite->room_index;
                if ((room_id < 0) || !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
                    if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                        goto init_loop;
                    }
                }
            }
            select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
init_loop:
            for (turn_or_height = 0; turn_or_height < DIRECTION_COUNT; turn_or_height++) {
                flags_or_heading = actor->creature.facing;
                if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
                    heading_delta = actor_turn_angle_offsets[turn_or_height];
                    candidate_heading = flags_or_heading - heading_delta;
                } else {
                    heading_delta = actor_turn_angle_offsets[turn_or_height];
                    candidate_heading = flags_or_heading + heading_delta;
                }
                if (check_movement_clearance_and_height(candidate_heading, sprite, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
                    if (turn_or_height >= NEAR_PLAYER_OPTIONS && limit_turn != 0) {
                        goto mask_and_return;
                    }
                    actor->creature.facing = candidate_heading;
                    actor->creature.path_x[(actor->creature.movement_queue_state & PATH_LENGTH_MASK)] =
                        sprite->tile_x;
                    actor->creature.path_y[(actor->creature.movement_queue_state & PATH_LENGTH_MASK)] =
                        sprite->tile_y;
                    actor->creature.movement_queue_state++;
                    update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                                          (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                              ? TILE_PLAYER_SIDE_COUNT_MASK
                                                              : TILE_OTHER_SIDE_COUNT_MASK);
                    direction = FACING_DIRECTION(actor->creature.facing);
                    sprite->tile_x += dir_step_x[direction];
                    sprite->tile_y += dir_step_y[direction];
                    set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                                     (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                         ? TILE_PLAYER_SIDE_COUNT_MASK
                                                         : TILE_OTHER_SIDE_COUNT_MASK);
                    break;
                }
                if (turn_or_height == 0) {
                    if ((reference_tile_object.tile_x != sprite->tile_x ||
                         reference_tile_object.tile_y != sprite->tile_y) &&
                        move_actor_after_in_turn_order(
                            actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }
            }
            if (turn_or_height >= DIRECTION_COUNT) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                update_actor_status_and_mp(actor);
                return;
            }
            body->route_room = sprite->room_index;
            actor->creature.pending_turn_updates--;
            g_dungeon_status.activity_counts.parts.pending_movement_count++;
            if (actor->creature.pending_turn_updates == 0) {
mask_and_return:
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            turn_or_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                           actor->creature.ground_height - HEIGHT_STEP);
            if (turn_or_height < TERRAIN_NO_FLOOR) {
                actor->creature.ground_height = turn_or_height;
            }
        }
    }
}

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its substate, and selects movement frames from the actor heading
 * relative to the camera.
 */
void begin_actor_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    sprite->frameTable = actor_movement_frames;
    select_record_entry_and_value(sprite, actor_movement_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
}
