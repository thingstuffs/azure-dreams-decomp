#include "dungeon/monster/sentinel_sprite.h"
#include "dungeon/effect/sprite.h"
#include "engine/graphics/sprite_animation.h"
#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/callback.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Dragon actor spawning, movement, attacks, and status animation callbacks. */
#include "dungeon/monster/dragon.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "shared/tile_object.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/turn_handler.h"
#include "shared/spell_ids.h"

ActorRecord *(*const dragon_spawn_entry)(s16 kind_flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_dragon;
void (*const dragon_update_entry)(ActorRecord *entity, ObjectPosition *motion,
                                  SpriteFrameState *part) = update_monster_motion_and_facing;

/* Creates Dragon at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_dragon(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;

    actor = NULL;
    node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_monster_motion_and_facing;
        actor->creature.species = MONSTER_DRAGON;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = dragon_direction_frames;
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
                    sprite->frameTable = dragon_sleep_direction_frames;
                }
            }
        }

        init_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = dispatch_monster_actions_without_special;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact.
 * update_monster_motion_and_facing_second does the same steps, only the branches of the landing stand in another
 * order. */
void update_monster_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler update_callback;
    ActorRecord *entity_base = entity;
    s16 previous_turn_updates;
    s32 view_direction;
    s16 direction_index;
    s16 frame_direction;
    void *call_entity;
    void *call_motion;
    SpriteFrameState *call_sprite;
    void *call_self;
    ActorActionHandler callback;
    s16 ground_height;
    s16 base_height;
    s32 entity_flags;
    u16 sprite_flags;
    u16 new_sprite_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = entity->action_callback.handler;
        if (callback == dispatch_monster_actions_without_special) {
            call_self = entity;
            callback(call_self, position, sprite, call_self);
            return;
        }
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    call_entity = entity;
    call_motion = position;
    call_sprite = sprite;
    previous_turn_updates = entity->creature.pending_turn_updates;
    call_self = entity;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_sprite, call_self) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != NULL) {
        update_callback(entity, position, sprite, entity);
    }
    dragon_callbacks[entity->action_id](entity, position, sprite, entity);

    if (previous_turn_updates != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, position, sprite, entity);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        view_direction = VIEW_DIRECTION(entity->creature.facing);
        direction_index = view_direction;
        frame_direction = view_direction;
        if (entity->sprite_direction != frame_direction) {
            if (sprite->frameTable != NULL) {
                u8 *facing_frames = sprite->frameTable;
                set_sprite_group_frame(sprite,
                                       facing_frames[frame_direction],
                                       sprite->frame_index);
            }
            entity->sprite_direction = view_direction;
        }

        if (dir_sprite_flag[direction_index] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        if (!(entity_base->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        apply_actor_status_tint(entity_base->creature.state_flags, &sprite->color);
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            new_sprite_flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            new_sprite_flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        sprite->flags = new_sprite_flags;
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (entity->action_state_flags & ACTION_NO_GRAVITY) {
        entity->fall_ticks = 0;
    } else {
        position->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    }
    entity->height_offset.value += position->velocity_z.v;

    if (!(entity->action_state_flags & ACTION_NO_LANDING)) {
        ground_height = (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                       entity_base->creature.ground_height - HEIGHT_STEP));
        if (ground_height < TERRAIN_NO_FLOOR) {
            base_height = entity_base->creature.ground_height;
            if (entity->height_offset.parts.high + base_height < ground_height) {
                entity_base->creature.state_flags &= ~ACTOR_GROUNDED;
            } else if (ground_height >= base_height) {
                entity->height_offset.value = 0;
                position->velocity_z.v = 0;
                entity_base->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
            } else {
                position->velocity_z.v = 0;
                entity_base->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
                entity->height_offset.parts.high = ground_height - entity_base->creature.ground_height;
            }

            entity_flags = entity_base->creature.state_flags;
            if (entity_flags & ACTOR_REFRESH_GROUND) {
                entity_base->creature.state_flags = entity_flags & ~ACTOR_REFRESH_GROUND;
                ground_height = (sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                               entity_base->creature.ground_height - HEIGHT_STEP));
                entity->height_offset.parts.high +=
                    entity_base->creature.ground_height - ground_height;
                entity_base->creature.ground_height = ground_height;
            }
        } else {
            entity_base->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        entity_base->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i = entity_base->creature.ground_height + entity->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}

static __inline__ void carry_out_dragon_action(enum TurnActionCode action,
                                               ActorRecord *body, ObjectPosition *position,
                                               SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_ATTACK:
    case TURN_ACTION_SPECIAL:
        handle_attack(body, position, sprite, actor);
        return;

    case TURN_ACTION_COMBINED_1:
    case TURN_ACTION_COMBINED_2:
    case TURN_ACTION_COMBINED_3:
        if (look_at_player_and_get_action(actor, sprite) == ACTOR_STATE_ATTACK) {
            begin_actor_spell_action(body, position, sprite,
                                     dragon_spell_direction_frames,
                                     dispatch_monster_actions_without_special);
            return;
        }
        /* Fall through to wait. */
    case TURN_ACTION_WAIT:
        update_actor_status_and_mp(actor);
        return;

    case TURN_ACTION_ABILITY_1:
    case TURN_ACTION_ABILITY_2:
    case TURN_ACTION_ABILITY_3:
        begin_actor_spell_action(body, position, sprite,
                                 dragon_spell_direction_frames,
                                 dispatch_monster_actions_without_special);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_dragon_move(body, position, sprite, actor);
        return;
    }
}

/* The special order uses the ordinary attack. Stands in the banks of Ashra, Dragon, Ifrit, Maximum, Metal and
 * Pulunpa. */
void dispatch_monster_actions_without_special(ActorRecord *body, ObjectPosition *position,
                                              SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_stored_entity_path);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != dragon_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, dragon_reset_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == dragon_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, dragon_reset_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            restore_ground_idle(body, sprite, actor, dragon_direction_frames);
        }
        restore_ground_motion(body);

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(body, position, sprite, dragon_hurt_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_dragon(body, position, sprite, actor);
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
                    resolve_dragon_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            }
            if (action_pending(actor)) {
                carry_out_dragon_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                        body, position, sprite, actor);
                return;
            }
        }
        choose_dragon_move(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
    if (!keep_current_frames(sprite)) {
        select_view_frames_if_changed(sprite, actor, dragon_direction_frames);
    }
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_stored_entity_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s32 next_x;
    s32 next_y;
    s32 step_count;
    s32 tile_mask;
    s16 direction;
    s16 move_result;
    s16 x;
    s32 y;
    s32 control_flags;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }

    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    select_view_frames_if_changed(sprite, actor, dragon_move_direction_frames);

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

    next_x = sprite->tile_x;
    next_y = sprite->tile_y;

    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(next_x, next_y, tile_mask);

    actor->creature.facing = direction;
    if (move_result == MOVE_UP) {
        if (!(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_monster_hop_to_tile(body, position, sprite, actor);
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
    } else {
        control_flags = body->action_state_flags;
        body->action_id = ACTOR_STATE_WALK;
        control_flags &= ~ACTION_NO_GRAVITY;
        body->action_state_flags = control_flags;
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

void choose_dragon_move(ActorRecord *body, ObjectPosition *position,
                        SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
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

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, and selects a camera-relative eight-way sprite entry
 * from dragon_path_step_direction_frames.
 */
void begin_monster_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u8 *directionTable;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    directionTable = dragon_path_step_direction_frames;
    SELECT_VIEW_FRAMES(sprite, directionTable, actor->creature.facing);
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_monster_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *neighbor;
    u16 status_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    close_path_choice(actor);
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x,
                                          sprite->tile_y, actor->creature.facing);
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
        SELECT_VIEW_FRAMES(sprite, dragon_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}

/* Once it can claim the action slot, puts the monster into the attack state, facing its way, and prepares the
 * strike, spending one turn update. */
void begin_monster_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, dragon_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_dragon_turn_choice(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = body;

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_dragon_move(entity, position, sprite, entity);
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
        choose_dragon_move(entity, position, sprite, entity);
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

/*
 * When the actor reaches its tile, pays the step MP, advances status timers and, if the floor trap check is positive,
 * resumes monster actions. In TURN_FAST, zeroes height_offset during the move and on resuming.
 */
void walk_dragon_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special;
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.value = body->height_offset.parts.high = 0;
            }
        }
    } else {
        if (g_dungeon_status.flags & TURN_FAST) {
            body->height_offset.value = body->height_offset.parts.high = 0;
        }
    }
}

/* Jumps to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void update_dragon_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 facing_flags;
    s32 frames_left;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, dragon_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_z.v = WORLD_UNITS(-14);
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_work.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_timer;
        body->height_offset.value -= body->action_work.height;
        if (frames_left != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;

            position->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;

            position->velocity_y.v = ((target_y - current_y) << 16) /
                                     body->action_timer;
            body->action_work.height += position->velocity_z.v;
            position->velocity_z.v += WORLD_UNITS(7) / 2;
        }
        body->height_offset.value += body->action_work.height;
        if (body->action_timer < 2) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }

    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, dragon_landing_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
    /* fallthrough */
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        u32 count_unsigned;
        s32 count_signed;

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);

        count_signed = g_dungeon_status.activity_counts.parts.pending_movement_count;
        count_unsigned = (u16)g_dungeon_status.activity_counts.parts.pending_movement_count;

        if (count_signed != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count = count_unsigned - 1;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (action_pending(actor)) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {

                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
            }
        }

finish:
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special;
            on_actor_status_updated(actor);
        }
    }
}

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_dragon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_monster_actions_without_special;
    }
}

/* ActorRecord.action_phase of the attack. */
enum DragonAttackPhase {
    DRAGON_ATTACK_CHOOSE = 0, /* go to STRIKE three times out of four, otherwise start the frames with the effect; off screen do the damage at once and go to FINISH */
    DRAGON_ATTACK_CREATE_EFFECT = 1, /* create the effect at frame 2, wait for the end of the frames */
    DRAGON_ATTACK_PLAY_EFFECT = 2, /* wait for the end of the frames that go with the effect; the damage test of the
                                    * next state already runs */
    DRAGON_ATTACK_STRIKE = 3, /* do the damage at frame 2 */
    DRAGON_ATTACK_FINISH = 0xFF, /* wait for the end of the frames, spend MP, give control back */
};

/* MP charged by DRAGON_ATTACK_FINISH. */
#define DRAGON_ATTACK_MP_COST 0x180 /* Spend one and a half MP when the attack finishes */

/* Sprite frame cues in the wind-up and strike clips of Dragon. */
enum DragonAttackFrame {
    DRAGON_ATTACK_EFFECT_FRAME = 2, /* Create the extra animated sprite on the wind-up frame */
    DRAGON_STRIKE_FRAME = 2, /* Play the strike sound and apply damage in the strike clip */
};

/* Chooses an attack animation with an optional sprite effect, applies damage, spends MP, and restores
 * movement. */
void update_dragon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SentinelSpriteNode *allocated_effect;
    SentinelSpriteNode *effect = NULL;
    SpriteFrameState *effect_sprite;
    ObjectPosition *effect_transform;

    body->action_timer--;
    switch (body->action_phase) {
    case DRAGON_ATTACK_CHOOSE:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = DRAGON_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        if (rand() & 3) {
            u8 *facing_frames;

            sprite->frameTable = dragon_strike_direction_frames;
            body->action_data.nodes[0] = NULL;
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite,
                                facing_frames
                                    [VIEW_DIRECTION(actor->creature.facing)],
                                0);
            body->action_phase = DRAGON_ATTACK_STRIKE;
            return;
        }
        SELECT_VIEW_FRAMES(sprite, dragon_attack_wind_up_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case DRAGON_ATTACK_CREATE_EFFECT:
        if ((sprite->frame_index == DRAGON_ATTACK_EFFECT_FRAME) &&
            (sprite->flags & SPRITE_ANIM_STEPPED)) {
            allocated_effect =
                (SentinelSpriteNode *)alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            body->action_data.nodes[0] = &allocated_effect->header;
            effect = allocated_effect;
            if (effect != NULL) {
                s32 color;

                register_node(&effect->header, project_sprite_chain);
                effect->header.update_callback = update_sprite_removing_on_sentinel;
                effect_transform = effect->header.position;
                *effect_transform = *position;
                effect->body.removal_sentinel = SENTINEL_SPRITE_ACTIVE;
                effect->body.facing = actor->creature.facing;

                effect_sprite = effect->header.sprite;
                effect_sprite->animation_resource = sprite->animation_resource;
                effect_sprite->scale_x = effect_sprite->scale_y = ONE;
                effect_sprite->flags = sprite->flags;
                effect_sprite->clut = sprite->clut;
                color = sprite->color.word;
                effect_sprite->frameTable = dragon_attack_effect_direction_frames;
                effect_sprite->color.word = color;
                select_sprite_entry(effect_sprite,
                                    dragon_attack_effect_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                    0);
            }
        }

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, dragon_attack_during_effect_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case DRAGON_ATTACK_PLAY_EFFECT:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            ObjectNodeHeader *active_effect;

            SELECT_VIEW_FRAMES(sprite, dragon_strike_direction_frames, actor->creature.facing);
            active_effect = body->action_data.nodes[0];
            if (active_effect != NULL) {
                SentinelSpriteEffectBody *effect_body = NODE_BODY(active_effect);

                effect_body->removal_sentinel = SENTINEL_SPRITE_REMOVE;
                body->action_data.nodes[0] = NULL;
            }
            body->action_phase++;
        }

    /* fallthrough */
    case DRAGON_ATTACK_STRIKE:
        if (((sprite->frame_index == DRAGON_STRIKE_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_phase = DRAGON_ATTACK_FINISH;
        }
        return;

    case DRAGON_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, DRAGON_ATTACK_MP_COST);
        body->action_callback.handler = dispatch_monster_actions_without_special;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }

        return;
    }
}

enum {
    DRAGON_SPELL_RELEASE_FRAME = 4,
    DRAGON_SPELL_HOLD_TICKS = 3
};

/* Dragon starts its three-tick release hold on a step to frame 4, a loop,
 * animation end or an offscreen update. The release tick counts toward the hold. */
void update_dragon_spell_cast(ActorRecord *body, ObjectPosition *position,
                              SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            cast_with_rows_and_advance(body, position, sprite, actor, ability,
                                       combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, dispatch_monster_actions_without_special);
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
        advance_spell_pose(body, sprite, DRAGON_SPELL_RELEASE_FRAME, DRAGON_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, dragon_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, dispatch_monster_actions_without_special);
        return;
    }
}

/* Applies the HP change with a slowing knockback; at zero HP starts the defeat sequence, else brings the actor back
 * to its tile and resumes its actions. */
void update_dragon_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 direction;
    s32 decel_threshold;
    ObjectNodeHeader *owner_node;
    s32 x_velocity;
    s32 y_velocity;
    s32 velocity_x;
    s32 x_speed;
    s32 velocity_y;
    s32 y_speed;

    direction = FACING_DIRECTION(actor->creature.movement_facing);

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            dir_step_x[direction] << 19;
        position->velocity_y.v =
            dir_step_y[direction] << 19;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, dragon_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        timer = RECOIL_DRAGON_TICKS;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = timer;

        x_velocity = position->velocity_x.v;
        position->velocity_x.v = x_velocity - x_velocity / 4;
        y_velocity = position->velocity_y.v;
        position->velocity_y.v = y_velocity - y_velocity / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        decel_threshold = 0x7FFF;
        velocity_x = position->velocity_x.v;
        x_speed = velocity_x;

        x_speed = abs(x_speed);
        if (decel_threshold < x_speed) {
            position->velocity_x.v = velocity_x -
                                     (dir_step_x[direction] << 15);
        }
        velocity_y = position->velocity_y.v;
        y_speed = velocity_y;

        y_speed = abs(y_speed);
        if (decel_threshold < y_speed) {
            position->velocity_y.v = velocity_y -
                                     (dir_step_y[direction] << 15);
        }

        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else {
            if (sprite->flags & SPRITE_ANIM_DONE) {
                body->action_timer = RECOIL_WAIT_DONE;
            }

            if (actor->creature.hp != 0) {
                s32 tile_origin_x;
                s32 current_origin_x;
                s32 slide_origin_y;
                s32 slide_current_origin_y;

                tile_origin_x = tile_origin(sprite->tile_x);
                current_origin_x = position->x.w.i - TILE_SIZE / 2;

                position->velocity_x.v = (tile_origin_x - current_origin_x) << 15;
                slide_origin_y = tile_origin(sprite->tile_y);
                slide_current_origin_y = position->y.w.i - TILE_SIZE / 2;

                position->velocity_y.v = (slide_origin_y - slide_current_origin_y) << 15;
            } else {
                position->velocity_x.v = 0;
                position->velocity_y.v = 0;
            }
        }

        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, dragon_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            s32 tile_origin_x;
            s32 current_origin_x;
            s32 settle_origin_y;
            s32 current_origin_y;

            tile_origin_x = tile_origin(sprite->tile_x);
            current_origin_x = position->x.w.i - TILE_SIZE / 2;

            position->velocity_x.v = (tile_origin_x - current_origin_x) << 16;
            settle_origin_y = tile_origin(sprite->tile_y);
            current_origin_y = position->y.w.i - TILE_SIZE / 2;

            position->velocity_y.v = (settle_origin_y - current_origin_y) << 16;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x,
                                       sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = dispatch_monster_actions_without_special;
        return;

    default:
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_dragon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_defeat_removal(body, position, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_dragon_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_dragon_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs dispatch_monster_actions_without_special when it returns
 * nonzero.
 */
void update_dragon_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special;
    }
}

/* Keeps the monster asleep, passing its turns with a 1 in 8 chance to wake near the player, then plays its wake-up
 * frames and resumes its actions. */
void update_sleeping_monster(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *direction_anims;
            DungeonGlobalStatus *dungeon_status;

            direction_anims = dragon_sleep_direction_frames;
            SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
            dungeon_status = &g_dungeon_status;
            dungeon_status->activity_counts.parts.pending_action_count--;
            body->action_phase++;
        }
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            s32 actor_flags;
            DungeonGlobalStatus *dungeon_status;

            dungeon_status = &g_dungeon_status;
            if (dungeon_status->flags & TURN_ACTORS_MOVE) {
                return;
            }

            if ((actor->creature.hp_delta != 0) &&
                (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0)) {
                return;
            }

            if (actor->creature.mp == 0) {
                if (dungeon_status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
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
                update_carried_dragon(body, position, sprite, actor);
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
            SELECT_VIEW_FRAMES(sprite, dragon_wake_direction_frames, actor->creature.facing);

            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = dispatch_monster_actions_without_special;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        SELECT_VIEW_FRAMES(sprite, dragon_wake_direction_frames, actor->creature.facing);

        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            body->action_callback.handler = dispatch_monster_actions_without_special;
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        body->action_callback.handler = dispatch_monster_actions_without_special;
        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_monster_mp_recovery_and_hover(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor) {

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = dragon_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT: {
        u32 entity_flags;

        if (actor->creature.mp != 0) {

            SELECT_VIEW_FRAMES(sprite, dragon_reset_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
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

        entity_flags = actor->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (entity_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_dragon(body, position, sprite, actor);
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

        SELECT_VIEW_FRAMES(sprite, dragon_reset_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
    } break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->creature.state_flags &= ~(ACTOR_ASLEEP | ACTOR_MP_EMPTY);
            body->action_callback.handler = dispatch_monster_actions_without_special;
        }

        return;
    }
}

/* Follows the carrier while the actor is lifted, swapping its sleep frames back if it is awake and has MP. Once set
 * down, resumes monster actions if the floor trap check is positive. */
void update_carried_dragon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0)
            body->action_callback.handler = dispatch_monster_actions_without_special;
    } else if (sprite->frameTable == dragon_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, dragon_move_direction_frames, actor->creature.facing);
    }
}

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_dragon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_monster_actions_without_special;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_monster_actions_without_special when it
 * returns nonzero.
 */
void settle_dragon_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special;
    }
}

/*
 * Runs update_actor_random_warp and installs dispatch_monster_actions_without_special when it returns
 * nonzero.
 */
void update_dragon_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special;
    }
}

/* Runs update_actor_fade_in and installs dispatch_monster_actions_without_special when it returns nonzero. */
void update_dragon_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite)) {
        body->action_callback.handler = dispatch_monster_actions_without_special;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_monster_actions_without_special when it
 * returns positive.
 */
void update_dragon_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = dispatch_monster_actions_without_special;
    }
}

/* Returns the monster to its normal behavior once it has landed, hovering again if it can.
 */
void finish_dragon_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_monster_actions_without_special;
    }
}
