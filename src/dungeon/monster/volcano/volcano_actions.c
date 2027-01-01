#include "shared/direction.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/monster/action_effects.h"
#include "dungeon/player/object/experience.h"
#include "dungeon/level/tile_flags.h"
#include "shared/object_node.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Volcano actor spawning, movement, attacks, spell sequences, and sprite effects. */
#include "dungeon/system.h"
#include "engine/cd.h"
#include "engine/scene.h"
#include "dungeon/monster/volcano.h"
#include "shared/actor_action_flags.h"
#include "shared/object_flags.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/turn_handler.h"
#include "dungeon/actor/animation.h"

ActorRecord *(*const volcano_spawn_entry)(s16, s16, s16, s16) = spawn_volcano;
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Creates a Volcano actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_volcano(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    SpriteFrameState *sprite;
    ActorRecord *actor_alias;
    ActorRecord *actor = NULL;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    s32 spawn_side;
    s8 saved_tile_x;
    s8 saved_tile_y;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object) {
        actor = NODE_BODY(object);
        actor->creature.species = MONSTER_VOLCANO;
        register_node(object, project_sprite_chain);
        position = object->position;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_y;
        actor_alias = actor;
        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            actor->action_callback.handler = update_volcano_turn;
            actor->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            actor->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            sprite->frameTable = volcano_direction_frames;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            actor->action_callback.handler = update_volcano_turn;
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
            sprite->frameTable = volcano_direction_frames;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if (!(actor->creature.property_flags & ACTOR_RESIST_SLEEP) && (generate_random_value() & 1)) {
                set_or_clear_actor_status_slot(actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                sprite->frameTable = volcano_sleep_direction_frames;
            }
            actor_alias->action_callback.handler = update_volcano_turn;
            sprite->frameTable = volcano_direction_frames;
        } else {
            actor->action_callback.handler = update_volcano_turn;
            sprite->frameTable = volcano_direction_frames;
        }
        object->update_callback = update_volcano_motion_and_facing;
        init_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor_alias->action_id = ACTOR_STATE_NONE;
        actor_alias->route_room = ROUTE_ROOM_NONE;
        try_move_actor_to_valid_position(actor_alias, position, sprite, actor);
    }
    return actor;
}
#include "dungeon/monster/volcano.h"

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_volcano_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor = entity;
    s32 direction;
    s16 direction_copy;
    s16 previous_turn_updates;
    ActorActionHandler callback;
    u16 sprite_flags;
    s16 floor_height;
    s16 ground_height;
    s16 direction_index;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = entity->action_callback.handler;
        if (early_callback == update_volcano_turn) {
            early_callback(entity, position, sprite, entity);
        } else {
            entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    previous_turn_updates = entity->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, position, sprite, entity) != 0) {
        return;
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(entity->creature.facing);
        direction_index = direction;
        direction_copy = direction;

        if (entity->sprite_direction != direction_index) {
            u8 *direction_frames = sprite->frameTable;
            if (direction_frames != NULL) {
                set_sprite_group_frame(sprite, direction_frames[direction_index], sprite->frame_index);
            }
            entity->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_copy] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }

        if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
            apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
        }
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
    }

    callback = entity->action_callback.handler;
    if (callback != NULL) {
        callback(entity, position, sprite, actor);
    }

    volcano_callbacks[entity->action_id](entity, position, sprite, actor);

    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, position, sprite, actor);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (entity->action_state_flags & ACTION_NO_GRAVITY) {
        entity->fall_ticks = 0;
    } else {
        position->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    }

    entity->height_offset.v += position->velocity_z.v;

    if (!(entity->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                     actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            ground_height = actor->creature.ground_height;
            if (entity->height_offset.w.i + ground_height < floor_height) {
                /* Clears the bit in the 16-bit word action_state_flags, where it is not kept; no effect. */
                entity->action_state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= ground_height) {
                    entity->height_offset.v = 0;
                } else {
                    entity->height_offset.w.i = floor_height - actor->creature.ground_height;
                }

                position->velocity_z.v = 0;
                actor->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
            }
            if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
                actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                             tile_center(sprite->tile_y),
                                                             actor->creature.ground_height - HEIGHT_STEP);
                entity->height_offset.w.i += actor->creature.ground_height - floor_height;
                actor->creature.ground_height = floor_height;
            }
        } else {
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i =
        actor->creature.ground_height + entity->height_offset.w.i;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
#include "dungeon/monster/volcano.h"

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void update_volcano_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *idle_frames;
    s8 room_index;
    u16 facing_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_actor_path_step(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == volcano_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, volcano_reset_direction_frames, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == volcano_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = NULL;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, volcano_reset_direction_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            idle_frames = volcano_idle_direction_frames;
            select_view_frames_if_changed(sprite, actor, idle_frames);
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, volcano_hurt_direction_frames)) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_volcano(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }

    room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_index;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y) {
            choose_volcano_move(body, position, sprite, actor);
            return;
        }
        if (!action_pending(actor)) {
            if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
                move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
            if (resolve_volcano_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!action_pending(actor)) {
                choose_volcano_move(body, position, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
            if (try_volcano_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
                begin_volcano_attack(body, position, sprite, actor);
            }
            return;

        case TURN_ACTION_SPECIAL:
            if (actor->creature.state_flags & ACTOR_CONFUSED) {
                if (!(actor->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
                    actor->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
                    actor->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
                }
            }
            if ((s16)try_begin_volcano_rock_creation(body, position, sprite, actor) != VOLCANO_ROCK_REJECTED) {
                return;
            }
            begin_volcano_rock_creation_failure(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3: {
            ActorRecord *primary_actor;
            s32 direction;

            direction = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y,
                &facing_flags);
            primary_actor = primary_actor_record;
            actor->creature.facing = direction;
            if (primary_actor->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, volcano_spell_direction_frames, update_volcano_turn);
                return;
            }
        }

        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, volcano_spell_direction_frames, update_volcano_turn);
            return;

        case TURN_ACTION_MOVE:
        case TURN_ACTION_UNUSED:
        default:
            choose_volcano_move(body, position, sprite, actor);
            return;
        }
    } else if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_id = room_index;

        if ((room_id < 0) || !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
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
    idle_frames = volcano_idle_direction_frames;
    if (sprite->frameTable == idle_frames) {
        return;
    }

    SELECT_VIEW_FRAMES(sprite, idle_frames, actor->creature.facing);
}
#include "dungeon/monster/volcano.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/monster/path_choice.h"

/* Even with an action pending, an enemy Volcano that is neither blind nor confused turns toward the player or along
 * its route. */
void choose_volcano_move(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_volcano_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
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
                s32 approach_octant = formation_direction(actor);
                u16 formation_x = reference_tile_object.tile_x + dir_step_x[approach_octant];
                u16 formation_y = reference_tile_object.tile_y + dir_step_y[approach_octant];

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
    } else {
        if (!action_pending(actor)) {
            neighbor = actor_ahead(actor, sprite);
            if (neighbor != NULL && (neighbor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
                within_drop_limit(neighbor, actor) &&
                side_heights_clear(actor, sprite)) {
                close_path_choice(actor);
                return;
            }
        }

        /* A pending action suppresses only the check ahead. */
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
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_actor_path_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 tile_mask;
    s16 move_result;
    s16 direction;
    s16 x;
    s32 y;
    s32 step_count;
    u8 new_x;
    u8 new_y;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    select_view_frames_if_changed(sprite, actor, volcano_move_direction_frames);

    x = sprite->tile_x;
    y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, tile_mask);

    direction = get_rounded_facing_and_rounding_flag(
        x,
        y,
        actor->creature.path_x[actor->creature.action_param],
        actor->creature.path_y[actor->creature.action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(direction, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, tile_mask);
    actor->creature.facing = direction;

    if (move_result == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST) &&
        !(sprite->flags & SPRITE_OFFSCREEN)) {
        begin_volcano_hop_to_tile(body, position, sprite, actor);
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
    step_count = actor->creature.movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, and selects a camera-relative eight-way sprite entry
 * from volcano_hop_start_direction_frames.
 */
void begin_volcano_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u8 *directionTable;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    directionTable = volcano_hop_start_direction_frames;
    SELECT_VIEW_FRAMES(sprite, directionTable, actor->creature.facing);
}
#include "dungeon/monster/volcano.h"

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_volcano_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    u8 *direction_table;
    ActorRecord *nearby_actor;
    s16 relative_height;
    u16 turn_flags;

    close_path_choice(actor);
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    nearby_actor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                                              actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, nearby_actor) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }
    turn_flags = g_dungeon_status.flags;
    if (turn_flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!action_pending(actor)) {
        if (turn_flags & TURN_PLAYER_STEP) {
            return MONSTER_ATTACK_DEFERRED;
        }
    }
    relative_height = -get_actor_height_difference(nearby_actor, actor);
    if (relative_height <= -ATTACK_HEIGHT_REACH || relative_height >= ATTACK_HEIGHT_REACH) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = ACTOR_QUICK_ATTACK_WIND_UP;
        body->action_callback.handler = NULL;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        direction_table = volcano_attack_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}
#include "dungeon/monster/volcano.h"

/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_volcano_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    close_path_choice(actor);
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = ACTOR_QUICK_ATTACK_WIND_UP;
            SELECT_VIEW_FRAMES(sprite, volcano_attack_direction_frames, actor->creature.facing);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        }
    }
}
#include "dungeon/monster/volcano.h"

/* If a rock can go on the tile ahead and Volcano may act, starts its rock-making gesture. */
s32 try_begin_volcano_rock_creation(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    u16 step_x;
    s32 camera_depth;
    ObjectNodeHeader *node;
    s16 next_x;   /* never assigned: read only in the arm below that never runs */
    s16 next_y;
    u16 rejection_code = VOLCANO_ROCK_REJECTED;
    u16 turn_flags;
    s32 direction;
    u16 base_x;
    u16 base_y;
    s16 x;
    s16 y;
    short *y_delta;
    short *x_delta;
    short *x_steps;
    s16 height;
    u16 step_y;
    s32 follow_frames;

    close_path_choice(actor);
    turn_flags = g_dungeon_status.flags;
    if (turn_flags & TURN_ACTORS_CHOOSE) {
        return VOLCANO_ROCK_DEFERRED;
    }

    if (!action_pending(actor)) {
        if (turn_flags & TURN_PLAYER_STEP) {
            return VOLCANO_ROCK_DEFERRED;
        }
    }

    if (try_claim_dungeon_action_slot(actor) != 0) {
        return VOLCANO_ROCK_DEFERRED;
    }

    node = NODE_HEADER(actor);
    apply_camera_offset_and_select_target(node, source_pos, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return VOLCANO_ROCK_DEFERRED;
    }

    base_x = sprite->tile_x;
    base_y = sprite->tile_y;
    x = base_x;
    y = base_y;
    direction = FACING_DIRECTION(actor->creature.facing);
    if (is_next_tile_blocked_or_without_floor(tile_origin(x), tile_origin(y), actor->creature.ground_height,
                                              direction << DIRECTION_SHIFT) != 0) {
        return VOLCANO_ROCK_REJECTED;
    }

    x_steps = dir_step_x;
    x_delta = x_steps + direction;
    y_delta = dir_step_y + direction;
    step_x = *x_delta;
    step_y = *y_delta;
    if (find_eligible_entry_at_coordinates(actor, (base_x + step_x) & 0xffff,
                                           (base_y + step_y) & 0xffff) != NULL) {
        return rejection_code;
    }

    if (increment_bounded_counter() == 0) {
        return rejection_code;
    }

    height = sample_terrain_surface_height(tile_center(x + *x_delta), tile_center(y + *y_delta),
                                           actor->creature.ground_height - HEIGHT_STEP);
    if (height > TERRAIN_NO_FLOOR) {
        return rejection_code;
    }
    if ((s16)(height - actor->creature.ground_height) < -0x3f) {
        return rejection_code;
    }
    body->action_phase = VOLCANO_SUMMON_BEGIN;
    body->action_callback.handler = NULL;
    body->action_id = VOLCANO_STATE_CREATE_ROCK;
    SELECT_VIEW_FRAMES(sprite, volcano_create_rock_direction_frames, actor->creature.facing);
    advance_status_timers(actor);
    /* BYTES: this branch leaves no code but is needed to match; its body is a guess. */
    if (rejection_code != 0) {
        x_delta += next_x;
        find_eligible_entry_at_coordinates(actor, x + *x_delta, next_y);
    }
    camera_depth = CAMERA_FOLLOW_DEPTH;
    follow_frames = CAMERA_FOLLOW_FRAMES;
    actor->creature.pending_turn_updates--;
    start_camera_tracking_if_near(node, source_pos, follow_frames, camera_depth);
    return VOLCANO_ROCK_STARTED;
}
#include "dungeon/monster/volcano.h"

/* Once it gets the action slot, starts Volcano's failed rock gesture (no rock) and uses up a turn. */
void begin_volcano_rock_creation_failure(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor) {
    close_path_choice(actor);
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = VOLCANO_STATE_CREATE_ROCK_FAILED;
            body->action_callback.handler = NULL;
            body->action_phase = VOLCANO_SUMMON_BEGIN;
            sprite->frameTable = &volcano_create_rock_direction_frames;
            select_sprite_entry(sprite,
                                volcano_create_rock_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                0);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
        }
    }
}
#include "dungeon/monster/volcano.h"

/* When the tile movement finishes, spends MP and advances status timers; unless a floor trap goes off, resumes the turn
 * actions and zeroes the height offset.
 */
void walk_volcano_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_volcano_turn;
            body->height_offset.v = 0;
        }
    }
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Values of SpriteFrameState.frame_index (Volcano hop). */
/* Launch on the step into frame two, or bypass the frame check if off screen or animation is done */
#define VOLCANO_HOP_TAKE_OFF_FRAME 2

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void update_volcano_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    u16 facing_flags;
    s32 hop_frames;
    s32 actor_flags;
    s32 target_x;
    s32 current_x;
    s32 current_y;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!((sprite->frame_index == VOLCANO_HOP_TAKE_OFF_FRAME &&
               (sprite->flags & SPRITE_ANIM_STEPPED)) ||
              (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            break;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        hop_frames = body->action_count;
        body->height_offset.v -= body->action_work.height;
        if (hop_frames != 0) {
            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - current_x) << 16) / hop_frames;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - (current_y = position->y.w.i - TILE_SIZE / 2)) << 16) /
                body->action_count;
            body->action_work.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 9;
        }

        body->height_offset.v += body->action_work.height;
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.v = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fall through */
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, volcano_idle_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
        break;
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);

        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (action_pending(actor)) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else {
            if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                if (actor_flags & ACTOR_PLAYER_AWARE) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
                }
            }
        }

        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_volcano_turn;
            on_actor_status_updated(actor);
        }
    }
}
#include "dungeon/monster/volcano.h"

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_volcano(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_volcano_turn;
    }
}
#include "dungeon/monster/volcano.h"

/* Values of SpriteFrameState.frame_index (Volcano attack). */
enum VolcanoAttackFrame {
    /* Volcano plays its strike sound when the attack animation steps onto frame seven */
    VOLCANO_STRIKE_SOUND_FRAME = 7,
    /* Resolve the attack on entering frame nine, or when the animation ends or goes off screen */
    VOLCANO_STRIKE_DAMAGE_FRAME = 9,
};

/* Resolve Volcano's attack on frame 9, at animation end or off screen. Spend 1 MP, resume turn handling and advance
 * status timers. */
void update_volcano_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_QUICK_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_QUICK_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_STRIKE:
        if ((sprite->frame_index == VOLCANO_STRIKE_SOUND_FRAME) &&
            (sprite->flags & SPRITE_ANIM_STEPPED)) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }
        if (((sprite->frame_index == VOLCANO_STRIKE_DAMAGE_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_phase++;
        } else {
            return;
        }
                        /* fall through */

    case ACTOR_QUICK_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_volcano_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        advance_status_timers(actor);
        break;

    default:
        break;
    }
}
#include "dungeon/monster/volcano.h"
#include "dungeon/monster/spell_turn.h"
#include "shared/spell_ids.h"

enum {
    VOLCANO_SPELL_RELEASE_FRAME = 3,
    VOLCANO_SPELL_HOLD_TICKS = 1
};

/* Volcano resumes the animation on the release tick. */
void update_actor_spell_action(ActorRecord *body, ObjectPosition *position,
                               SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            cast_with_linked_effect_and_advance(body, actor, ability, combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_volcano_turn);
        return;
    }

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_SPELL_FINISH:
        advance_spell_pose(body, sprite, VOLCANO_SPELL_RELEASE_FRAME, VOLCANO_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, volcano_idle_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_always_spending(body, actor, update_volcano_turn);
        return;
    }
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Volcano takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_volcano_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    ObjectNodeHeader *owner_node;
    s32 velocity_x;
    s32 velocity_y;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 19;
        position->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 19;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, volcano_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = ACTOR_RECOIL_FALLBACK_TICKS;
        } else {
            timer = RECOIL_WAIT_FOR_ANIMATION;
        }
        body->action_timer = timer;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        velocity_x = position->velocity_x.v;
        position->velocity_x.v = velocity_x - velocity_x / 4;
        velocity_y = position->velocity_y.v;
        position->velocity_y.v = velocity_y - velocity_y / 4;
        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp != 0) {
            body->action_timer = 8;
            body->action_phase++;
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        begin_actor_defeat_with_frames(body, position, sprite, volcano_defeat_direction_frames);
        return;

    case ACTOR_RECOIL_SETTLE:
        timer = body->action_timer;
        if (timer > 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v =
                ((target_x - current_x) << 16) / timer;
            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((target_y - current_y) << 16) / body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        if ((sprite->flags & SPRITE_ANIM_DONE) &&
            actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, volcano_defeat_direction_frames);
            return;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

            owner_node = g_dungeon_status.pending_display_owner;
            if (owner_node == NODE_HEADER(actor)) {
                g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
            }
            body->action_callback.handler = update_volcano_turn;
            return;
        }

    default:
        return;
    }
}
#include "dungeon/monster/volcano.h"

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_volcano(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    update_actor_defeat_removal(body, position, sprite, actor);
}
#include "dungeon/monster/volcano.h"

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_volcano_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}
#include "dungeon/monster/volcano.h"

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_volcano_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

#include "dungeon/monster/volcano.h"

/*
 * Runs update_actor_hop_and_grow and installs update_volcano_turn when it
 * returns nonzero.
 */
void update_volcano_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor) != 0)
        body->action_callback.handler = update_volcano_turn;
}
#include "dungeon/monster/volcano.h"

/* Processes actor status while waiting for an effect to clear, then restores the normal animation and
 * movement. */
void update_sleeping_monster_and_resume_at_once(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                                ActorRecord *actor) {
    ObjectPosition *saved_position;
    u8 *direction_anims_2;

    saved_position = position;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *direction_anims;

            direction_anims = volcano_sleep_direction_frames;
            SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_phase++;
        }
        return;
    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            s32 entity_flags;

            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }

            if ((actor->creature.hp_delta != 0) &&
                (apply_healing_or_begin_recoil(body, saved_position, sprite, NULL) != 0)) {
                return;
            }

            if (actor->creature.mp == 0) {
                if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(body, saved_position, sprite, actor);
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            entity_flags = actor->creature.state_flags;
            if (entity_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, saved_position, sprite, actor);
                return;
            }

            if (entity_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, saved_position, sprite, actor);
                update_carried_volcano(body, saved_position, sprite, actor);
                return;
            }

            if (actor->creature.pending_turn_updates == 0) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);

            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin;
                s8 room_index;

                origin = &reference_tile_object;
                room_index = sprite->room_index;
                if ((((room_index == origin->room_index) &&
                      (room_index >= 0)) ||
                     (get_tile_chebyshev_distance(origin, sprite) < WAKE_RANGE_TILES)) &&
                    ((generate_random_value() & SLEEP_WAKE_ROLL_MASK) == 0)) {
                    end_actor_status_effects(actor, STATUS_SLEEP);
                }
            }

            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }
        }

        direction_anims_2 = volcano_idle_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims_2, actor->creature.facing);
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        body->action_callback.handler = update_volcano_turn;
    }
}
#include "dungeon/monster/volcano.h"

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_monster_mp_recovery_and_resume_at_once(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                                 ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = volcano_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            SELECT_VIEW_FRAMES(sprite, volcano_idle_direction_frames, actor->creature.facing);
            body->action_callback.handler = update_volcano_turn;
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            return;
        }
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                return;
            }
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_volcano(body, position, sprite, actor);
            return;
        }
        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->creature.mp == 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, volcano_idle_direction_frames, actor->creature.facing);
        body->action_callback.handler = update_volcano_turn;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
    }
}
#include "dungeon/monster/volcano.h"

/* Follows the carrier while the actor is lifted, swapping its sleep frames back if it is awake and has MP. Once set
 * down, resumes its turn actions if the floor trap check is positive. */
void update_carried_volcano(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_volcano_turn;
    } else if (sprite->frameTable == volcano_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, volcano_move_direction_frames, actor->creature.facing);
    }
}
#include "dungeon/monster/volcano.h"

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_actor_and_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_volcano_turn;
    }
}
#include "dungeon/monster/volcano.h"

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_volcano_turn
 * when it returns nonzero.
 */
void settle_volcano_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor) != 0)
        body->action_callback.handler = update_volcano_turn;
}
#include "dungeon/monster/volcano.h"

/*
 * Runs update_actor_random_warp and installs update_volcano_turn when
 * it returns nonzero.
 */
void update_volcano_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor) != 0)
        body->action_callback.handler = update_volcano_turn;
}
#include "dungeon/monster/volcano.h"

/*
 * Runs update_actor_fade_in and installs update_volcano_turn when it
 * returns nonzero.
 */
void update_volcano_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite) != 0) body->action_callback.handler = update_volcano_turn;
}
#include "dungeon/monster/volcano.h"

/*
 * Runs resolve_actor_floor_trap_once and installs update_volcano_turn
 * when it returns positive.
 */
void update_volcano_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING)
        body->action_callback.handler = update_volcano_turn;
}
#include "dungeon/monster/volcano.h"

/*
 * Once the monster stands on the floor, gives control back to its turn handler. Does the same as finish_monster_fall
 * of other monsters: that one tests the result for > 0, this one for != 0, and it is never negative.
 */
void finish_monster_fall_on_nonzero(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor) != 0)
        body->action_callback.handler = update_volcano_turn;
}
#include "dungeon/monster/volcano.h"
#include "engine/entity.h"

/* Displays directional effects, creates a rock actor on the tile ahead, sets its HP, and spends MP. */
void update_volcano_rock_summon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    switch (body->action_phase) {
    case VOLCANO_SUMMON_BEGIN: {
        u16 sprite_flags = sprite->flags;

        if (sprite_flags & SPRITE_OFFSCREEN) {
            sprite->flags = sprite_flags | SPRITE_ANIM_DONE;
            body->action_phase = VOLCANO_SUMMON_FINISH;
            return;
        }
        body->action_phase = VOLCANO_SUMMON_CALL;
    }
                        /* fall through */
    case VOLCANO_SUMMON_CALL:
        if (((sprite->frame_index == VOLCANO_SUMMON_CALL_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            display_formatted_actor_message(actor);
            play_sound_if_enabled(AUDIO_VOLCANO_SUMMON);
            create_four_gray_sprite_effects(body, position, sprite);
            body->action_data.nodes[0] = create_gray_sprite_ahead(body, position, sprite);
            body->action_phase++;
        }
        return;

    case VOLCANO_SUMMON_FINISH: {
        s16 capped_hp;
        s32 total_hp;
        s32 hp_bonus;
        u32 offset_index;
        u32 direction_bits;
        short *x_offsets;
        u32 player_side;
        s32 global_flags;
        s16 spawn_height;
        u16 ground_height;
        s32 world_x;
        s16 *x_offset;
        s16 *y_offset;
        ObjectNodeHeader *gray_sprite_node;
        ActorRecord *summoned_actor;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        gray_sprite_node = body->action_data.nodes[0];
        gray_sprite_node->flags |= NODE_REMOVE;

        global_flags = object_flag_block.flags;
        direction_bits = actor->creature.facing >> 8;
        ground_height = actor->creature.ground_height;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;

        offset_index = (direction_bits >> 1) & DIRECTION_MASK;
        x_offsets = dir_step_x;
        x_offset = x_offsets + offset_index;
        world_x = tile_origin(sprite->tile_x + *x_offset);
        y_offset = &dir_step_y[offset_index];
        spawn_height = sample_terrain_surface_height(world_x, tile_origin(sprite->tile_y + *y_offset),
                                                     ground_height - HEIGHT_STEP);

        if (actor->creature.ground_height < spawn_height) {
            spawn_height = actor->creature.ground_height;
        }

        player_side = actor->creature.state_flags & ACTOR_PLAYER_SIDE;
        summoned_actor = create_rock_actor(
            player_side != 0,
            (s16)(sprite->tile_x + *x_offset),
            (s16)(sprite->tile_y + *y_offset),
            spawn_height);
        init_monster_from_stats(summoned_actor, MONSTER_ROCK);

        hp_bonus = (actor->creature.level * 2) + (generate_random_value() & 3);
        total_hp = summoned_actor->creature.max_hp + hp_bonus;
        capped_hp = total_hp;
        if (total_hp >= ACTOR_STAT_LIMIT) {
            capped_hp = ACTOR_STAT_MAX;
        }
        summoned_actor->creature.hp = capped_hp;
        summoned_actor->creature.max_hp = capped_hp;

        spend_actor_mp(actor, MP_POINTS(4));
        set_record_integer_tile_center(position, sprite->tile_x,
                                       sprite->tile_y);
        body->action_callback.handler = update_volcano_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }
    }
}
#include "dungeon/monster/volcano.h"

/* Runs Volcano's summoning gesture without making a rock: shows the message and sprite effects, then spends MP at a
 * base cost of 4. An offscreen start skips the message, sound and sprites. The base MP cost stays the same. */
void update_volcano_summon_without_rock(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    u16 flags;

    switch (body->action_phase) {
    case VOLCANO_SUMMON_BEGIN:
        flags = sprite->flags;
        if (flags & SPRITE_OFFSCREEN) {
            sprite->flags = flags | SPRITE_ANIM_DONE;
            body->action_phase = VOLCANO_SUMMON_FINISH;
            return;
        }
        body->action_phase = VOLCANO_SUMMON_CALL;

    /* fallthrough */
    case VOLCANO_SUMMON_CALL:
        if (!((sprite->frame_index == VOLCANO_SUMMON_CALL_FRAME) &&
              (sprite->flags & SPRITE_ANIM_STEPPED)) &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        display_entity_action_message(actor);
        play_sound_if_enabled(AUDIO_VOLCANO_SUMMON);
        create_four_gray_sprite_effects(body, position, sprite);
        body->action_phase++;
        return;

    case VOLCANO_SUMMON_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(4));
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            body->action_callback.handler = update_volcano_turn;
            g_dungeon_status.active_actor = NULL;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }

        return;
    }
}
#include "dungeon/monster/volcano.h"

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_volcano_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_volcano_move(entity, position, sprite, entity);
        result = 0;
        return result;
    }
    switch (turn_choice) {
    case TURN_CHOICE_WAIT:
        entity->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(entity);
        result = 0;
        return result;
    case TURN_CHOICE_MOVE:
        choose_volcano_move(entity, position, sprite, entity);
        result = 0;
        return result;
    case TURN_CHOICE_ACT:
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(entity) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if ((g_dungeon_status.flags & TURN_PLAYER_STEP) == 0) {
            result = 1;
            return result;
        }
        break;
    }
    result = 0;
    entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return result;
}
#include "dungeon/monster/volcano.h"

/* Grows and animates the sprite, damps horizontal motion, accelerates vertically, and removes finished
 * effects. */
void update_gray_sprite_burst_effect(void *body, ObjectPosition *position, SpriteFrameState *sprite) {
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
        return;
    }

    sprite->scale_y += ONE / 8;
    sprite->scale_x = sprite->scale_y;
    position->velocity_x.v /= 2;
    position->velocity_y.v /= 2;
    position->velocity_z.v -= 20000;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Creates four gray sprite effects with randomized rotation and motion along the actor's facing. */
void create_four_gray_sprite_effects(ActorRecord *actor, ObjectPosition *source_position,
                                     SpriteFrameState *source_sprite) {
    SVECTOR offset;
    s32 effect_index;
    ActorRecord *owner;
    void (*update_callback)(void *, ObjectPosition *, SpriteFrameState *);
    SpriteFrameState *origin;
    SpriteSourceEntry *sprite_entry;
    SpriteFrameState *render_data;
    ObjectPosition *motion;
    ObjectNodeHeader *effect;

    origin = source_sprite;
    offset.vz = 0;
    offset.vy = 0;
    offset.vx = 0;
    owner = actor;
    get_sprite_attachment_offset(origin->source, origin, &offset, 0);
    update_callback = update_gray_sprite_burst_effect;
    for (effect_index = 0; effect_index < 4; effect_index++) {
        effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
            sprite_entry = &secondary_sprite;
            render_data = effect->sprite;
            effect->update_callback = update_callback;
            render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = 0x60;
            render_data->flags = set_flags(render_data->flags, SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            render_data->tpage_abr = set_flags(render_data->tpage_abr, BLEND_ADD);
            select_record_entry_and_value(render_data, sprite_entry, 0);
            advance_sprite_animation_and_textures(render_data);
            render_data->angle_z = rand() % ANGLE_FULL_TURN;
            render_data->scale_x = render_data->scale_y = ONE;
            register_node(effect, project_sprite_chain);
            motion = effect->position;
            *motion = *source_position;
            motion->x.w.i = offset_coord(motion->x.w.i, offset.vx);
            motion->y.w.i = offset_coord(motion->y.w.i, offset.vy);
            motion->z.w.i = offset_coord(motion->z.w.i, offset.vz);
            motion->velocity_x.v = (rcos(owner->creature.facing) >> 4) << 11;
            motion->velocity_y.v = (rsin(owner->creature.facing) >> 4) << 11;
            motion->velocity_z.v = 0x9C40;
        }
    }
}

#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/*
 * Increments the 16-bit counter and, while its signed value is below nine, adds 0x100 to Y scale
 * and copies it to X scale. Advances sprite animation each update.
 */
void update_growing_gray_sprite_effect(GrowingGraySpriteBody *body, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite) {
    u16 scale;

    body->age_ticks++;
    if (body->age_ticks < 9) {
        scale = sprite->scale_y + 0x100;
        sprite->scale_x = sprite->scale_y = scale;
    }
    advance_sprite_animation_and_textures(sprite);
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Place the growing rock sprite on the tile ahead. Raise it to the floor if it would be below it. */
ObjectNodeHeader *create_gray_sprite_ahead(ActorRecord *actor, ObjectPosition *initial_position,
                                           SpriteFrameState *source_sprite) {
    SpriteFrameState *sprite;
    ObjectPosition *position;
    GrowingGraySpriteBody *effect_state;
    ObjectNodeHeader *effect;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        s32 world_y;
        s32 direction_offset;
        s32 height_limit;
        s32 world_x;

        effect_state = NODE_BODY(effect);
        effect->update_callback = update_growing_gray_sprite_effect;
        effect_state->age_ticks = 0;
        effect_state->direction = FACING_DIRECTION(actor->creature.facing);
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(0, 505);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, volcano_rock_sprite_sources, 0);
        advance_sprite_animation_and_textures(sprite);
        sprite->scale_x = sprite->scale_y = ONE / 2;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        *position = *initial_position;

        direction_offset = effect_state->direction;
        world_x = ((source_sprite->tile_x + (u16)dir_step_x[direction_offset]) << 16) >> 10;
        world_y = ((source_sprite->tile_y + (u16)dir_step_y[direction_offset]) << 16) >> 10;
        position->x.w.i = world_x + TILE_SIZE / 2;
        position->y.w.i = world_y + TILE_SIZE / 2;
        height_limit = sample_terrain_surface_height(world_x, world_y, actor->creature.ground_height - HEIGHT_STEP)
                       << 16;
        if (height_limit < position->z.v) {
            position->z.v = height_limit;
        }
        return effect;
    }
    return NULL;
}

#include "dungeon/monster/volcano.h"

/*
 * Appends the entity text and expanded volcano_rock_spawn_suffix_text message to an unused text buffer, terminates it,
 * and displays it with fullwidth adjustment.
 */
void display_formatted_actor_message(ActorRecord *actor) {
    s8 *message;
    s8 *cursor;

    cursor = get_unused_text_buffer();
    message = cursor;
    cursor = append_entity_display_text(actor, cursor);
    cursor = expand_text_control_codes(volcano_rock_spawn_suffix_text, cursor);
    clear_byte_and_advance(cursor);
    display_text_with_fullwidth_adjustment(message);
}

#include "dungeon/monster/volcano.h"

/*
 * Appends the entity display text to an unused buffer, expands the volcano_action_suffix_text message after it,
 * terminates the text, and displays it with fullwidth adjustment.
 */
void display_entity_action_message(ActorRecord *actor) {
    s8 *message;
    s8 *cursor;

    cursor = get_unused_text_buffer();
    message = cursor;
    cursor = append_entity_display_text(actor, cursor);
    cursor = expand_text_control_codes(volcano_action_suffix_text, cursor);
    clear_byte_and_advance(cursor);
    display_text_with_fullwidth_adjustment(message);
}
