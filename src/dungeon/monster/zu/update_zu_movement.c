#include "dungeon/data.h"
#include "shared/fade_effect.h"
#include "dungeon/actor/animation.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/effect/particle.h"
#include "slus.h"
#include "dungeon/level/room_flags.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
/* Zu actor spawning, action dispatch, movement, and the light beam of its bark. */
#include "dungeon/actor.h"
#include "engine/cd.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "dungeon/monster/zu.h"
#include "dungeon/effect/particle/vertex_transform.h"
#include "dungeon/actor/status.h"
#include "engine/texture.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/callback.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/motion.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/def_table.h"
#include "dungeon/monster/zu_frames.h"
#include "dungeon/actor/lifecycle.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile.h"
#include "engine/scene.h"
#include "dungeon/monster/turn_handler.h"

ActorRecord *(*const zu_spawn_entry)(s16, s16, s16, s16) = spawn_zu;
void (*const zu_update_entry)(ActorRecord *, ObjectPosition *, SpriteFrameState *) = update_zu_motion_and_facing;
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/position_views.h"

struct SpriteFrameState;

struct ObjectNodeHeader;

/* Creates Zu at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_zu(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;

    actor = NULL;
    node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_zu_motion_and_facing;
        actor->creature.species = MONSTER_ZU;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = zu_direction_frames;
        sprite->tile_x = tile_x;

        if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) == MONSTER_SPAWN_FAMILIAR) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) >= MONSTER_SPAWN_HELPER) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if (!(actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    actor->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = zu_sleep_direction_frames;
                }
            }
        }

        init_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = update_zu_turn;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_work.parts.ticks = 0;
        body->height_offset.parts.high = -48;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_trail_views.h"

struct ActorRecord;
struct ObjectPosition;

/* Update entity behavior, movement, sprite facing, and ground-relative height. */
void update_zu_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    FamiliarRecord *creature = &entity->creature;
    ActorActionHandler choice_callback;
    ActorActionHandler update_callback;
    s16 pending_updates;
    s16 ground_offset;
    s16 ground_height;
    s32 ground_delta;
    s16 view_direction;
    s32 bob_offset;
    u16 sprite_flags;

    bob_offset = 0;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        choice_callback = entity->action_callback.handler;
        if (choice_callback == update_zu_turn) {
            choice_callback(entity, position, sprite, entity);
            return;
        }
        creature->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    pending_updates = creature->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, position, sprite, entity) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != NULL) {
        update_callback(entity, position, sprite, entity);
    }
    zu_callbacks[entity->action_id](entity, position, sprite, entity);
    if (pending_updates != creature->pending_turn_updates) {
        try_move_actor_to_valid_position(entity, position, sprite, entity);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (!(creature->state_flags & ACTOR_HOVERING) &&
        !(entity->action_state_flags & ACTION_NO_GRAVITY)) {
        position->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    } else {
        entity->fall_ticks = 0;
    }
    entity->height_offset.value += position->velocity_z.v;
    sprite_flags = sprite->flags;

    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        view_direction = VIEW_DIRECTION(creature->facing);
        if (entity->sprite_direction != view_direction) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite,
                                   facing_frames[view_direction],
                                   sprite->frame_index);
            entity->sprite_direction = view_direction;
        }

        if (dir_sprite_flag[view_direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }

        if (entity->action_id != ACTOR_STATE_DEFEAT) {
            apply_actor_status_tint(creature->state_flags, &sprite->color);
        }

        if (!(creature->state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            creature->state_flags &= ~ACTOR_HOVERING;
        }

        creature->state_flags &= ~ACTOR_GROUNDED;
        if (creature->state_flags & ACTOR_HOVERING) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                s32 bob_wave = rsin(
                    (entity->action_work.parts.ticks * ANGLE_FULL_TURN) / 40);
                if (entity->action_id == ACTOR_STATE_SPELL) {
                    bob_offset = bob_wave >> 10;
                } else {
                    bob_offset = bob_wave >> 9;
                }
                entity->action_work.parts.ticks = (entity->action_work.parts.ticks + 1) % 40;
            }

            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                              creature->ground_height - HEIGHT_STEP) -
                                creature->ground_height;
                if (entity->height_offset.parts.high > ground_offset - 48) {
                    entity->height_offset.parts.high -= HOVER_STEP;
                } else if (ground_offset - 58 > entity->height_offset.parts.high) {
                    entity->height_offset.parts.high += HOVER_STEP;
                }
            }
        } else {

            entity->action_work.parts.ticks = 0;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {

                ground_delta = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             creature->ground_height - HEIGHT_STEP) -
                               creature->ground_height;
                if (entity->height_offset.parts.high > ground_delta) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    creature->state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        creature->state_flags &= ~ACTOR_GROUNDED;

        if (!(creature->state_flags & ACTOR_HOVERING)) {
            entity->action_work.parts.ticks = 0;
            entity->height_offset.parts.high -= bob_offset;
            bob_offset = 0;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {

                ground_delta = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             creature->ground_height - HEIGHT_STEP) -
                               creature->ground_height;
                if (entity->height_offset.parts.high > ground_delta) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    creature->state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                s32 bob_wave = rsin(
                    (entity->action_work.parts.ticks * ANGLE_FULL_TURN) / 40);
                if (entity->action_id == ACTOR_STATE_SPELL) {
                    bob_offset = bob_wave >> 10;
                } else {
                    bob_offset = bob_wave >> 9;
                }
                entity->action_work.parts.ticks = (entity->action_work.parts.ticks + 1) % 40;
            }

            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                              creature->ground_height - HEIGHT_STEP) -
                                creature->ground_height;
                if (entity->height_offset.parts.high > ground_offset - 48) {
                    entity->height_offset.parts.high -= HOVER_STEP;
                } else if (ground_offset - 58 > entity->height_offset.parts.high) {
                    entity->height_offset.parts.high += HOVER_STEP;
                }
            }
        }

        entity->action_work.parts.ticks = 0;
    }

    if (creature->state_flags & ACTOR_REFRESH_GROUND) {
        creature->state_flags &= ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                      tile_center(sprite->tile_y),
                                                      creature->ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            entity->height_offset.parts.high += creature->ground_height - ground_height;
            creature->ground_height = ground_height;
        }
    }

    position->z.w.i =
        creature->ground_height + entity->height_offset.parts.high + bob_offset;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}

#include "dungeon/monster/zu.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"

static __inline__ void carry_out_zu_action(enum TurnActionCode action,
                                           ActorRecord *body, ObjectPosition *position,
                                           SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_SPECIAL:
        begin_zu_bark(body, position, sprite, actor);
        return;

    case TURN_ACTION_ATTACK:
        if (try_zu_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            begin_zu_attack(body, position, sprite, actor);
        }
        return;

    case TURN_ACTION_WAIT:
        update_actor_status_and_mp(actor);
        return;

    case TURN_ACTION_COMBINED_1:
    case TURN_ACTION_COMBINED_2:
    case TURN_ACTION_COMBINED_3:
        if (look_at_player_and_get_action(actor, sprite) != ACTOR_STATE_ATTACK) {
            update_actor_status_and_mp(actor);
            return;
        }
        /* Fall through to cast. */
    case TURN_ACTION_ABILITY_1:
    case TURN_ACTION_ABILITY_2:
    case TURN_ACTION_ABILITY_3:
        begin_actor_spell_action(body, position, sprite, zu_spell_direction_frames, update_zu_turn);
        return;

    case TURN_ACTION_MOVE:
    default:
        select_zu_movement(body, position, sprite, actor);
        return;
    }
}

/* Barking is a separate action. Zu resets the hover counter when switching to default
 * frames or starting carried motion. */
void update_zu_turn(ActorRecord *body, ObjectPosition *position,
                    SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_zu_path);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != zu_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, zu_action_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == zu_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, zu_action_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        mark_idle(body);
        if (sprite->frameTable != zu_direction_frames) {
            body->action_work.parts.ticks = 0;
            sprite->frameTable = zu_direction_frames;
            select_sprite_entry(sprite, zu_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                body->action_work.parts.ticks);
        }
        resume_hover(body, actor);

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(body, position, sprite, zu_hurt_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->action_work.parts.ticks = 0;
            update_carried_zu(body, position, sprite, actor);
            return;
        }

        level_up_and_check_replacement(body, position, sprite, actor);
    }

    if (update_room_and_check_turn(sprite, actor)) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (!on_player_tile(sprite)) {
            if (!action_pending(actor)) {
                if (defer_turn_choice(actor) ||
                    resolve_zu_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            }
            if (action_pending(actor)) {
                carry_out_zu_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                    body, position, sprite, actor);
                return;
            }
        }
        select_zu_movement(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
}

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status.h"
#include "shared/sprite_frame_state.h"

/* Advance the entity along its stored path and update its movement state. */
void advance_zu_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 step_count;
    s32 old_x;
    s32 old_y;
    s32 new_x;
    s32 new_y;
    s32 cell_mask;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    if (sprite->frameTable != zu_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, zu_direction_frames, actor->creature.facing);
        body->action_work.parts.ticks = 0;
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    cell_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        cell_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, cell_mask);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    cell_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        cell_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, cell_mask);

    actor->creature.facing = get_rounded_facing_and_rounding_flag(
        old_x, old_y, sprite->tile_x, sprite->tile_y,
        &body->action_state_flags);
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = NULL;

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

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/monster/path_choice.h"

/* Zu can enter hover-only tiles, in formation and on detours. */
void select_zu_movement(ActorRecord *body, ObjectPosition *position,
                        SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_zu_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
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

                if (approach_formation_hovering(body, sprite, actor, formation_x, formation_y)) {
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

        if (hover_step_clearance(trial_angle, sprite, actor) > MOVE_BLOCKED) {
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

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Checks the actor on the tile ahead and its height, and starts Zu's attack on it when allowed. */
s16 try_zu_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *neighbor;
    u16 status_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    close_path_choice(actor);
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!action_pending(actor) && (status_flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = 0;
        body->action_callback.handler = NULL;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        SELECT_VIEW_FRAMES(sprite, zu_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Starts the monster's attack in its current frames with gravity off, once it gets the action slot; a pending turn
 * is used up. */
void begin_zu_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            u8 *facing_frames;

            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite,
                                facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                                0);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/player/object/action_state.h"
/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_zu_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        select_zu_movement(entity, position, sprite, entity);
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
        select_zu_movement(entity, position, sprite, entity);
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

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Moves a hovering monster to its tile. On arrival it pays the MP of a step and its status timers run on; unless a
 * floor trap goes off, it goes back to its behavior. In fast turns it is put at hover height at once. */
void walk_zu_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_zu_turn;
            /* On a fast turn only: HOVER_HEIGHT first; the next frames lift Zu back to its own height, about -48. */
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.parts.high = HOVER_HEIGHT;
            }
        }
    } else if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there. */
void update_pushed_monster(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_zu_turn;
    }
}

#include "dungeon/monster/zu.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"

/* ActorRecord.action_phase of the attack. */
enum ZuAttackPhase {
    ZU_ATTACK_BEGIN = 0, /* start upwards and back; off screen do the damage at once and go to RETURN */
    ZU_ATTACK_RISE = 1, /* rise faster and faster for four ticks */
    ZU_ATTACK_AIM = 2, /* slow down for four ticks, then stop, set the attack frames and wait for their end */
    ZU_ATTACK_DIVE = 3, /* dive at the target for four ticks, then do the damage */
    ZU_ATTACK_RECOVER = 4, /* wait for the end of the frames */
    ZU_ATTACK_RETURN = 0xFF, /* glide back to the tile centre, spend MP, give control back */
};

/* Animates Zu's backward windup and forward strike, emits particles while returning, then recenters and
 * spends MP. */
void update_zu_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_x;
    s32 direction_y;
    s32 mask_or_color;
    s32 actor_flags;
    s32 initial_angle_x;
    void *source;
    s32 hover_mask;
    s32 facing;
    s32 sprite_flags;
    s32 index;
    s32 state;
    BankEffectFadeBody *particle_state;
    SpriteFrameState *particle_sprite;
    struct ObjectNodeHeader *particle;

    index = FACING_DIRECTION(actor->creature.facing);
    direction_x = dir_step_x[index];
    direction_y = dir_step_y[index];
    state = body->action_phase;
    body->action_timer--;

    switch (state) {
    case ZU_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ZU_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        mask_or_color = ~ACTOR_GROUNDED;
        hover_mask = ~ACTOR_HOVERING;
        position->velocity_x.v = -direction_x << 18;
        position->velocity_y.v = -direction_y << 18;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor_flags = actor->creature.state_flags;
        actor_flags &= mask_or_color;
        actor_flags &= hover_mask;
        actor->creature.state_flags = actor_flags;
        body->action_timer = 4;
        position->velocity_z.v = WORLD_UNITS(-3);
        body->action_phase++;
        return;

    case ZU_ATTACK_RISE:
        position->velocity_z.v += position->velocity_z.v >> 2;
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ZU_ATTACK_AIM:
        position->velocity_x.v -= position->velocity_x.v >> 3;
        position->velocity_y.v -= position->velocity_y.v >> 3;
        position->velocity_z.v -= position->velocity_z.v >> 3;
        if ((body->action_timer == 4) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            position->velocity_x.v = 0;
            position->velocity_y.v = 0;
            position->velocity_z.v = 0;
            SELECT_VIEW_FRAMES(sprite, zu_attack_direction_frames, actor->creature.facing);
        }
        if (body->action_timer > 0) {
            return;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_timer = 4;
        position->velocity_x.v = (direction_x << 18) + (direction_x << 17);
        position->velocity_y.v = (direction_y << 18) + (direction_y << 17);
        play_sound_if_enabled(AUDIO_MONSTER_LUNGE);
        body->action_phase++;
        return;

    case ZU_ATTACK_DIVE:
        body->height_offset.value += WORLD_UNITS(8);
        position->velocity_x.v += direction_x << 18;
        position->velocity_y.v += direction_y << 18;
        if (body->action_timer > 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);

        body->action_phase++;
        return;

    case ZU_ATTACK_RECOVER:
        body->height_offset.value += WORLD_UNITS(8);
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_z.v = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_HOVERING;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_timer = state;
        body->action_phase = ZU_ATTACK_RETURN;
        return;

    case ZU_ATTACK_RETURN:
        position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 15) >> 1;
        position->velocity_y.v = (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 15) >> 1;
        if (!(sprite->flags & SPRITE_OFFSCREEN) &&
            (body->action_timer != 0)) {
            for (index = 9; index >= 0; index--) {
                particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    register_node(particle, project_sprite_chain);
                    particle_state = NODE_BODY(particle);
                    particle->update_callback = update_zu_effect_fade;
                    particle_sprite = particle->sprite;
                    particle_state->origin.vx =
                        position->x.w.i - (direction_x * 40);
                    particle_state->origin.vy =
                        position->y.w.i - (direction_y * 40);
                    particle_state->origin.vz = position->z.w.i;
                    particle_state->offset.vx = rand() & 0xF;
                    particle_state->offset.vy = 0;
                    particle_state->offset.vz = (rand() & 0xF) + 8;
                    initial_angle_x = rand();
                    mask_or_color = COLOR_BRIGHT_GRAY;
                    particle_state->rotation.vx = initial_angle_x;
                    facing = (u16)actor->creature.facing;
                    particle_state->countdown = 5;
                    particle_state->rotation.vz = facing;
                    sprite_flags = particle_sprite->flags;
                    particle_sprite->scale_x = particle_sprite->scale_y = ONE;
                    particle_sprite->tpage_abr = BLEND_ADD_QUARTER;
                    particle_sprite->frame_entry = directional_effect_entries;
                    particle_sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    source = directional_effect_entries->source;
                    particle_sprite->frame_index = 0;
                    particle_sprite->frame_ticks = 0;
                    particle_sprite->color.word = mask_or_color;
                    particle_sprite->source = source;
                }
            }
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x,
                                       sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_zu_turn;
        g_dungeon_status.active_actor = NULL;
        SELECT_VIEW_FRAMES(sprite, zu_direction_frames, actor->creature.facing);
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        actor_update_node_cursor = NODE_HEADER(actor);
        return;

    default:
        return;
    }
}

#include "common.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "dungeon/monster/spell_turn.h"
#include "shared/spell_ids.h"

enum {
    ZU_SPELL_RELEASE_TICKS = 4,
    ZU_SPELL_SCATTER_TICKS = 4,
    ZU_SPELL_CAST_HEIGHT = -48
};

/* Zu controls its own height until the pose ends. */
void update_zu_spell_cast(ActorRecord *body, ObjectPosition *position,
                          SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            create_scattered_sprite_spawner(position, ZU_SPELL_SCATTER_TICKS);
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            start_countdown_and_advance(body, ZU_SPELL_RELEASE_TICKS);
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_zu_turn);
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
        body->height_offset.parts.high +=
            (ZU_SPELL_CAST_HEIGHT - body->height_offset.parts.high) >> 3;
        advance_spell_countdown(body, sprite);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        actor->creature.state_flags |= ACTOR_HOVERING;
        /* Use the hover counter as the frame index. Movement resets it while hovering is off. */
        if (sprite->frameTable != zu_direction_frames) {
            sprite->frameTable = zu_direction_frames;
            select_sprite_entry(sprite, zu_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                body->action_work.parts.ticks);
        }

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, update_zu_turn);
        return;
    }
}

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"

/* ActorRecord.action_timer controls the slide and settling in update_zu_recoil. */
enum ZuRecoilTimer {
    ZU_RECOIL_WAIT_FOR_ANIMATION = -1, /* Slide until the hurt animation ends */
    ZU_RECOIL_TIMER_DONE = 0, /* The slide is over */
    ZU_RECOIL_SETTLE_TICKS = 5, /* Move back toward the tile center for this many ticks */
};

/* Plays Zu's recoil from a hit: applies the HP change and starts the defeat at 0 HP, else slides Zu back to its tile
 * and restores hovering and idle frames. */
void update_zu_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer_signed;
    s32 direction;
    ObjectNodeHeader *owner_node;
    s32 state;
    s32 timer_wide;
    u32 entity_flags;
    u16 action_state_flags;

    state = body->action_phase;
    direction = FACING_DIRECTION(actor->creature.movement_facing);

    switch (state) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            position->velocity_z.v = WORLD_UNITS(-3);
            begin_actor_defeat_with_frames(body, position, sprite, zu_hurt_direction_frames);
            return;
        }

        position->velocity_x.v =
            dir_step_x[direction] << 18;
        position->velocity_y.v =
            dir_step_y[direction] << 18;
        position->velocity_z.v = WORLD_UNITS(2);

        action_state_flags = body->action_state_flags;
        action_state_flags |= ACTION_NO_GRAVITY;
        body->action_state_flags = action_state_flags;
        entity_flags = actor->creature.state_flags;
        entity_flags &= ~ACTOR_GROUNDED;
        entity_flags &= ~ACTOR_HOVERING;
        actor->creature.state_flags = entity_flags;

        body->action_phase++;
        timer_signed = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer_signed = 8;
        }
        body->action_timer = timer_signed;

        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
        return;
    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -=
            dir_step_x[direction] << 15;
        position->velocity_y.v -= dir_step_y[direction] << 15;

        timer_signed = body->action_timer;
        timer_wide = (u16)body->action_timer;
        if (timer_signed > RECOIL_WAIT_DONE) {
            body->action_timer = timer_wide - 1;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }

        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            body->action_phase = ACTOR_DEFEAT_WAIT;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            position->velocity_z.v = WORLD_UNITS(-3);
            begin_actor_defeat_with_frames(body, position, sprite, zu_hurt_direction_frames);
        } else {
            body->action_timer = ZU_RECOIL_SETTLE_TICKS;
            body->action_phase++;
        }
        return;
    case ACTOR_RECOIL_SETTLE:
        position->velocity_z.v = WORLD_UNITS(-3);
        if (body->action_timer != ZU_RECOIL_TIMER_DONE) {
            s32 tile_coord;
            s32 position_offset;

            tile_coord = sprite->tile_x << TILE_SHIFT;
            position_offset = position->x.w.i;
            position_offset -= TILE_SIZE / 2;
            position->velocity_x.v = (tile_coord - position_offset) << 15;
            tile_coord = sprite->tile_y << TILE_SHIFT;
            position_offset = position->y.w.i;
            position_offset -= TILE_SIZE / 2;
            position->velocity_y.v = (tile_coord - position_offset) << 15;
        }

        body->action_timer--;
        if (body->action_timer > ZU_RECOIL_TIMER_DONE) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        actor->creature.state_flags |= ACTOR_HOVERING;
        SELECT_VIEW_FRAMES(sprite, zu_direction_frames, actor->creature.facing);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_zu_turn;
        break;
    default:
        return;
    }
}

#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"

#include "dungeon/level/unlink_entity_node_api.h"

/* Advance the object removal animation, fade its sprite, and release it when finished. */
void update_zu_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction = FACING_DIRECTION(actor->creature.movement_facing);
    s32 step_x = dir_step_x[direction];
    s32 step_y = dir_step_y[direction];

    position->velocity_z.v += WORLD_UNITS(3) / 4;

    switch (body->action_phase) {
    case ACTOR_DEFEAT_WAIT:
        position->velocity_x.v = step_x << 16;
        position->velocity_y.v = step_y << 16;
        position->velocity_z.v = WORLD_UNITS(-3) / 2;
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase++;
    /* fallthrough */
    case ACTOR_DEFEAT_ANNOUNCE:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            if (!(actor->creature.property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(actor);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_PLAY_OUT:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        body->action_timer = COLOR_NEUTRAL_LEVEL;
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_FADE_OUT:
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = body->action_timer;
        body->action_timer -= 16;
        if (body->action_timer >= 16) {
            return;
        }
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(actor);
        detach_record_and_update_slot_state(actor);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                              (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                  ? TILE_PLAYER_SIDE_COUNT_MASK
                                                  : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        NODE_MARK_REMOVE(actor);
        return;
    default:
        return;
    }
}

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Zu hops to the player's place and shrinks: runs the shared routine. */
void update_zu_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Removes the actor from the floor: calls advance_actor_removal with the same arguments. */
void update_monster_removal_second(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* When the hop-and-grow arrival ends, resumes update_zu_turn. */
void update_monster_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_zu_turn;
    }
}

#include "common.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_trail_views.h"

/* Updates actor state, animation, and transition counters. */
void update_sleeping_zu(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, zu_sleep_direction_frames, actor->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;
    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, zu_wake_direction_frames, actor->creature.facing);
            actor_flags = actor->creature.state_flags | ACTOR_HOVERING;
            actor->creature.state_flags = actor_flags;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags = actor_flags & ~ACTOR_ASLEEP;
                body->action_callback.handler = update_zu_turn;
            } else {
                body->action_timer = 3;

                g_dungeon_status.activity_counts.parts.pending_action_count++;
                body->action_phase++;
            }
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
        if (actor->creature.mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(body, position, sprite, actor);
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (actor_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->action_work.parts.ticks = 0;
            update_carried_zu(body, position, sprite, actor);
            return;
        }
        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            ActorRecord *owner = primary_actor_record;

            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(owner->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin = &reference_tile_object;
            s8 room_index = sprite->room_index;

            if (((room_index == origin->room_index) && (room_index >= 0)) ||
                (get_tile_chebyshev_distance(origin, sprite) < WAKE_RANGE_TILES)) {
                if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                    end_actor_status_effects(actor, STATUS_SLEEP);
                }
            }
        }
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, zu_wake_direction_frames, actor->creature.facing);
        actor_flags = actor->creature.state_flags | ACTOR_HOVERING;
        actor->creature.state_flags = actor_flags;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->creature.state_flags = actor_flags & ~ACTOR_ASLEEP;
            body->action_callback.handler = update_zu_turn;
        } else {
            body->action_timer = 3;

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
        }
        return;
    case ACTOR_REST_END:
        body->action_timer--;
        if (body->action_timer <= 0) {
            position->velocity_z.v = WORLD_UNITS(-16);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_z.v = 0;
        body->action_work.parts.ticks = 0;
        SELECT_VIEW_FRAMES(sprite, zu_direction_frames, actor->creature.facing);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        body->action_callback.handler = update_zu_turn;
    }
}

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/position_views.h"

/* Show Zu resting while it recovers MP and update the pending action count. Restore hovering when MP returns and
 * resume actions after recovery. */
void wait_zu_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectPosition *saved_position;
    DungeonGlobalStatus *dungeon_state;
    ActorRecord *saved_entity;
    u8 state;
    s32 direction;

    saved_position = position;

    state = body->action_phase;
    saved_entity = actor;
#define actor saved_entity
    switch (state) {
    case ACTOR_REST_BEGIN: {
        DungeonGlobalStatus *dungeon_status;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        dungeon_status = &g_dungeon_status;
        dungeon_status->activity_counts.parts.pending_action_count--;
        sprite->frameTable = zu_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, zu_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            DungeonGlobalStatus *dungeon_status;

            sprite->frameTable = zu_action_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, zu_action_direction_frames[direction & DIRECTION_MASK], 0);
            actor->creature.state_flags |= ACTOR_HOVERING;
            dungeon_status = &g_dungeon_status;
            dungeon_status->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if ((actor->creature.hp_delta != 0) &&
            apply_healing_or_begin_recoil(body, saved_position, sprite, NULL)) {
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, saved_position, sprite, actor);
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, saved_position, sprite, actor);
            body->action_work.parts.ticks = 0;
            update_carried_zu(body, saved_position, sprite, actor);
            return;
        }

        if (actor->creature.pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            ActorRecord *owner = primary_actor_record;

            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(owner->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->creature.mp == 0) {
            return;
        }

        sprite->frameTable = zu_action_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, zu_action_direction_frames[direction & DIRECTION_MASK], 0);
        actor->creature.state_flags |= ACTOR_HOVERING;
        dungeon_state->activity_counts.parts.pending_action_count++;

        body->action_phase++;
        return;

    case ACTOR_REST_END: {
        DungeonGlobalStatus *dungeon_status;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        dungeon_status = &g_dungeon_status;
        dungeon_status->activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
        body->action_callback.handler = update_zu_turn;
        return;
    }

    default:
        return;
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Follow the carrier while the actor is lifted, restoring its frames if it is awake and has MP. Once set down,
 * resume its behavior unless a floor trap goes off. */
void update_carried_zu(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_zu_turn;
            return;
        }
    } else if (sprite->frameTable == zu_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, zu_direction_frames, actor->creature.facing);
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there. */
void update_thrown_monster(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_zu_turn;
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Interpolate the actor toward its terrain tile; once the move finishes, return control to update_zu_turn. */
void settle_monster_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_zu_turn;
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Run Zu's random warp: it spins and rises; an actor outside the party is removed, a party member lands and returns
 * to update_zu_turn. */
void update_monster_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_zu_turn;
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Restore the bank actor callback after the resident state check succeeds. */
void update_monster_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                            ActorRecord *unused_actor) {
    if (update_actor_fade_in(body, position, sprite) != 0) {
        body->action_callback.handler = update_zu_turn;
    }
}

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"

/* BankEffectFadeBody.phase controls Zu’s attack particles. */
enum ZuParticlePhase {
    ZU_PARTICLE_FADE = 0, /* Advance the animation, dim the particle and rotate its offset */
    ZU_PARTICLE_REMOVE = 1, /* Mark the faded particle for removal */
};

/* Updates the effect's motion and fade, then marks it for removal. */
void update_zu_effect_fade(BankEffectFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    VertexTransformRequest transform;
    SVECTOR transformed_pos;
    s32 quarter_offset;
    u16 offset_z;
    s32 rotation_jitter;
    s32 rotation_x;

    switch (effect->phase) {
    case ZU_PARTICLE_FADE:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        sprite->color.word += 0xFFE7E7E8;
        if ((u8)sprite->color.word < 0x30U) {
            effect->phase++;
        }

        offset_z = effect->offset.vz + 10;
        quarter_offset = (offset_z << 16) >> 18;
        effect->offset.vz = offset_z;
        effect->offset.vx = -(quarter_offset * quarter_offset) >> 4;

        rotation_jitter = rand() & 0x7F;

        /* BYTES: A signed read changes the compiled angle update. */
        rotation_x = (u16)effect->rotation.vx;
        rotation_x += 0x140;
        rotation_x += rotation_jitter;
        effect->rotation.vx = rotation_x;
        effect->offset.vx += effect->countdown >> 1;
        if (effect->countdown & 1) {
            effect->offset.vz++;
        }

        transform.source = &effect->offset;
        transform.destination = &transformed_pos;
        transform.rotation = effect->rotation;
        transform.translation = effect->origin;
        transform.count = 1;
        transform.rotation_mode = VERTEX_ROT_X_THEN_Y_THEN_Z;
        transform_rotated_vertices(&transform);
        position->x.w.i = transformed_pos.vx;
        position->y.w.i = transformed_pos.vy;
        position->z.w.i = transformed_pos.vz;
        effect->countdown--;
        break;
    case ZU_PARTICLE_REMOVE:
        NODE_MARK_REMOVE(effect);
        break;
    }
}

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

/* Starts Zu's bark at the actor ahead once no activity is pending, and shows its message. */
void begin_zu_bark(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 property_flags;
    ActorRecord *actor_alias;
    void *message_start;
    void *text_cursor;
    ActorRecord *target;
    u8 *table_base;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = ZU_STATE_BARK;
        body->action_phase = ZU_BARK_BEGIN;
        if (actor->creature.state_flags & ACTOR_CONFUSED) {
            property_flags = actor->creature.property_flags;
            if (!(property_flags & ACTOR_CONFUSION_ROLLED)) {
                property_flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.property_flags = property_flags;
                actor->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
            }
        }
        target = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                                            actor->creature.facing);
        table_base = zu_bark_direction_frames;
        actor->creature.target = target;
        SELECT_VIEW_FRAMES(sprite, table_base, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        text_cursor = get_unused_text_buffer();
        actor_alias = actor;
        message_start = text_cursor;
        text_cursor = append_entity_display_text(actor_alias, message_start);
        clear_byte_and_advance(expand_text_control_codes(zu_action_message_suffix, text_cursor));
        display_text_with_fullwidth_adjustment(message_start);
    }
}

#include "common.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/actor/timed_visual_scale_steps.h"

const ParameterRecord5 zu_bark_scale_x_steps = { { ONE, 3072, ONE, 6144, 5120 } };
const ParameterRecord5 zu_bark_scale_y_steps = { { ONE, 6144, ONE, 2048, 3072 } };

/* Zu barks at its target: a familiar not set to stand moves to the next AI mode, others may be paralysed; a
 * bark-proof talent stops it. Spends MP (base 8). */
void update_zu_bark(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR spawn_offset;
    Record10 scale_x_steps = zu_bark_scale_x_steps.scale_steps;
    Record10 scale_y_steps = zu_bark_scale_y_steps.scale_steps;
    u16 animation_flags;
    s16 timer;
    ObjectNodeHeader *beam_or_target_node;
    CylindricalEffectWork *beam;
    ActorRecord *target;

    body->action_work.parts.ticks--;

    switch (body->action_phase) {
    case ZU_BARK_BEGIN:
        animation_flags = sprite->flags;
        if (animation_flags & SPRITE_OFFSCREEN) {
            target = actor->creature.target;
            if (target != NULL) {
                apply_bark_to_actor(target, ZU_BARK_PARALYSIS_CHANCE_LIMIT, ZU_BARK_PARALYSIS_DURATION);
                body->action_phase = ZU_BARK_FINISH;
            } else {
                body->action_phase = ZU_BARK_FINISH;
            }
            return;
        }

        if (!(animation_flags & SPRITE_ANIM_DONE)) {
            return;
        }

        if (get_sprite_attachment_offset(sprite->source, sprite, &spawn_offset, 0) == NULL) {
            spawn_offset.vx = spawn_offset.vy = spawn_offset.vz = 0;
        }

        beam_or_target_node = alloc_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (beam_or_target_node != NULL) {
            register_node(beam_or_target_node, zu_object_callback);
            beam_or_target_node->update_callback = update_blinking_light_beam;
            beam = NODE_BODY(beam_or_target_node);
            beam->origin.vx = position->x.w.i + spawn_offset.vx;
            beam->origin.vy = position->y.w.i + spawn_offset.vy;
            beam->origin.vz = position->z.w.i + spawn_offset.vz;
            beam->shade = ZU_BEAM_INITIAL_RED;
            beam->timer = 1;
        }
        play_sound_if_enabled(AUDIO_ZU_BARK);

        body->action_timer = ZU_BARK_HOLD_TICKS;
        body->action_phase++;
        return;
    case ZU_BARK_HOLD:
        target = actor->creature.target;
        if (target != NULL) {
            timer = body->action_timer;
            if (timer >= ZU_BARK_SCALE_BASE) {
                beam_or_target_node = NODE_HEADER(actor->creature.target);
                if (timer < ZU_BARK_SCALE_END) {
                    beam_or_target_node->sprite->scale_x = scale_x_steps.scales[timer - ZU_BARK_SCALE_BASE];
                    beam_or_target_node->sprite->scale_y = scale_y_steps.scales[body->action_timer -
                                                                                ZU_BARK_SCALE_BASE];
                }
            }
        }

        if (body->action_timer == ZU_BARK_APPLY_AT) {
            target = actor->creature.target;
            if (target != NULL) {
                apply_bark_to_actor(target, ZU_BARK_PARALYSIS_CHANCE_LIMIT, ZU_BARK_PARALYSIS_DURATION);
            }
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, zu_bark_wait_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case ZU_BARK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            position->velocity_x.v = position->velocity_y.v = 0;
            spend_actor_mp(actor, MP_POINTS(8));
            SELECT_VIEW_FRAMES(sprite, zu_bark_return_direction_frames, actor->creature.facing);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            body->action_callback.handler = update_zu_turn;
        }
        break;
    }
}

#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
struct SpriteFrameState;

/* Special counter values of CylindricalEffectWork.stage in the blinking bark beam. */
enum ZuBeamStage {
    ZU_BEAM_BEFORE_HOLD = 7, /* Set the next delay to ten ticks before switching the beam on */
    ZU_BEAM_BRIGHTEN = 8, /* Increase the beam shade each tick during the long hold */
    ZU_BEAM_END = 0xF, /* Remove the beam after the last toggle */
};

/* Switches the light beam on and off by a timer, waits longer after stage 7 and removes it at stage 15. */
void update_blinking_light_beam(CylindricalEffectWork *beam) {
    u16 next_delay;

    if (beam->stage == ZU_BEAM_BRIGHTEN) {
        beam->shade += 8;
    }
    beam->timer--;
    if (beam->timer <= 0) {
        next_delay = 1;
        if (beam->stage == ZU_BEAM_BEFORE_HOLD) {
            next_delay = 10;
        }
        beam->timer = next_delay;
        beam->shade = (beam->shade == 0) << 7;
        beam->stage++;
    }
    if (beam->stage == ZU_BEAM_END) {
        NODE_MARK_REMOVE(beam);
    }
}
