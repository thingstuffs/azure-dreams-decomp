#include "engine/graphics/line_packet.h"
#include "shared/ot_link.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "shared/object_node.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Arachne actor spawning, action updates, movement, and wireframe effects. */
#include "dungeon/monster/arachne.h"
#include "shared/actor_action_flags.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "engine/cd.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "slus.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "dungeon/actor/animation.h"
#include "shared/disc_layout.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/spell_turn.h"
#include "shared/spell_ids.h"

ActorRecord *(*const arachne_spawn_entry)(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_arachne;
void (*const arachne_update_entry)(ActorRecord *entity, ObjectPosition *motion,
                                   SpriteFrameState *part) = update_arachne_motion_and_facing;

/* Creates Arachne at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_arachne(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;

    actor = NULL;
    node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_arachne_motion_and_facing;
        actor->creature.species = MONSTER_ARACHNE;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = arachne_direction_frames;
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
                    set_or_clear_actor_status_slot(actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = arachne_sleep_direction_frames;
                }
            }
        }

        init_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_arachne_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler update_callback;
    ActorRecord *entity_base = entity;
    s16 previous_turn_updates;
    s32 view_direction;
    s16 direction_index;
    s16 direction_copy;
    void *call_entity;
    void *call_motion;
    void *call_sprite;
    void *call_self;
    ActorActionHandler callback;
    s16 ground_height;
    s16 base_height;
    s32 entity_flags;
    u16 sprite_flags;
    u16 new_sprite_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = entity->action_callback.handler;
        if (callback == dispatch_monster_actions_without_special_wait_on_level_up) {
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
    arachne_callbacks[entity->action_id](entity, position, sprite, entity);

    if (previous_turn_updates != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, position, sprite, entity);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        view_direction = VIEW_DIRECTION(entity->creature.facing);
        direction_index = view_direction;
        direction_copy = view_direction;
        if (entity->sprite_direction != direction_copy) {
            if (sprite->frameTable != NULL) {
                u8 *facing_frames = sprite->frameTable;
                set_sprite_group_frame(sprite,
                                       facing_frames[direction_copy],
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
                ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                              tile_center(sprite->tile_y),
                                                              entity_base->creature.ground_height - HEIGHT_STEP);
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

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. Stands in
 * the banks of Arachne, Block and Unicorn. */
void dispatch_monster_actions_without_special_wait_on_level_up(ActorRecord *body, ObjectPosition *position,
                                                               SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *idle_frames;
    u16 facing_flags;
    s16 target_angle;
    s32 actor_flags;
    s8 room_index;
    u16 action_flags;
    ActorRecord *primary_actor;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_actor_path_script_step(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        u8 *reset_frames;

        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == arachne_sleep_direction_frames) {
            return;
        }
        reset_frames = arachne_reset_frames;
        SELECT_VIEW_FRAMES(sprite, reset_frames, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == arachne_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = NULL;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, arachne_reset_frames) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            u8 *direction_frames = arachne_direction_frames;

            select_view_frames_if_changed(sprite, actor, direction_frames);
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, arachne_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_arachne(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            if (apply_pending_actor_level_up(body, position, sprite, actor) != 0) {
                wait_to_begin_arachne_replacement(body, position, sprite, actor);
            }
        }
    }

    room_index = ((s8)find_active_room_at_tile((u8)sprite->tile_x, (u8)sprite->tile_y));
    sprite->room_index = room_index;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_arachne_move(body, position, sprite, actor);
            return;
        }

        action_flags = actor->creature.action_flags;
        if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_arachne_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                choose_arachne_move(body, position, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_arachne_attack(body, position, sprite, actor) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_arachne_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            target_angle = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
            primary_actor = primary_actor_record;
            actor->creature.facing = target_angle;
            if (primary_actor->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, arachne_shoot_direction_frames,
                                         dispatch_monster_actions_without_special_wait_on_level_up);
                return;
            }

        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, arachne_shoot_direction_frames,
                                     dispatch_monster_actions_without_special_wait_on_level_up);
            return;

        default:
            choose_arachne_move(body, position, sprite, actor);
            return;
        }
    }

    actor_flags = actor->creature.state_flags;
    if ((actor_flags & ACTOR_PLAYER_SIDE) == 0) {
        if ((room_index < 0) ||
            ((dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM) == 0)) {
            if ((actor_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) == 0) {
                if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                                                              reference_tile_object.tile_x,
                                                              reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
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
    idle_frames = arachne_direction_frames;
    if (sprite->frameTable == idle_frames) {
        return;
    }
    SELECT_VIEW_FRAMES(sprite, idle_frames, actor->creature.facing);
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_actor_path_script_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    s32 next_x;
    s32 next_y;
    s32 step_count;
    s32 tile_mask;
    s16 heading;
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

    select_view_frames_if_changed(sprite, actor, arachne_move_direction_frames);

    x = sprite->tile_x;
    y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, tile_mask);

    heading = get_rounded_facing_and_rounding_flag(
        x,
        y,
        actor->creature.path_x[actor->creature.action_param],
        actor->creature.path_y[actor->creature.action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);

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

    actor->creature.facing = heading;
    if (move_result == MOVE_UP) {
        if (!(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_arachne_hop_to_tile(body, position, sprite, actor);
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

void choose_arachne_move(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_arachne_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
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
 * from arachne_hop_start_direction_frames.
 */
void begin_arachne_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u8 *directionTable;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    directionTable = arachne_hop_start_direction_frames;
    SELECT_VIEW_FRAMES(sprite, directionTable, actor->creature.facing);
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        SELECT_VIEW_FRAMES(sprite, arachne_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}

/* Once it can claim the action slot, puts the monster into the attack state, facing its way, and prepares the
 * strike, spending one turn update. */
void begin_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, arachne_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_arachne_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_arachne_move(entity, position, sprite, entity);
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
        choose_arachne_move(entity, position, sprite, entity);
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
 * resumes its actions with height_offset 0. In TURN_FAST, also zeroes its high part during the move.
 */
void walk_arachne_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        body->height_offset.value = 0;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = 0;
    }
}

/* Arcs to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void update_arachne_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    u16 facing_flags;
    s32 frames_left;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, arachne_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_z.v = WORLD_UNITS(-16);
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
            position->velocity_z.v += WORLD_UNITS(4);
        }
        body->height_offset.value += body->action_work.height;
        if (body->action_timer < 0) {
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
            SELECT_VIEW_FRAMES(sprite, arachne_landing_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        u32 count;
        s32 signed_count;

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);

        signed_count = g_dungeon_status.activity_counts.parts.pending_movement_count;
        count = (u16)g_dungeon_status.activity_counts.parts.pending_movement_count;

        if (signed_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count = count - 1;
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

        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
            on_actor_status_updated(actor);
        }
    }
}

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_arachne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        }
    }
}

/* ActorRecord.action_phase of the attack. */
enum ArachneAttackPhase {
    ARACHNE_ATTACK_BEGIN = 0, /* step back; off screen do the damage at once and go to RETURN */
    ARACHNE_ATTACK_STEP_BACK = 1, /* wait eight ticks, then set the attack frames */
    ARACHNE_ATTACK_SHOOT = 2, /* at frame 4 create the web and hold the frame; off screen at once */
    ARACHNE_ATTACK_HIT = 3, /* do the damage when ten ticks are left, wait for the rest */
    ARACHNE_ATTACK_RECOVER = 4, /* wait eight ticks, then set the walk frames */
    ARACHNE_ATTACK_RETURN = 0xFF, /* glide back until the fourth update or the end of the frames, snap to the tile
                                   * center, spend MP and give control back */
};

/* The attack checks SpriteFrameState.frame_index in the shooting animation. */
#define ARACHNE_WEB_FRAME 4 /* Pause the shooting animation and create the web at the sprite attachment */

/* Animates a backward step and wireframe attack, applies damage, then recenters the actor and spends MP. */
void update_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR effect_offset;
    s32 dir_x;
    s32 dir_y;
    s32 direction;
    s32 state;
    s16 timer;
    s32 shifted_timer;
    ActorRecord *action_actor;
    ObjectNodeHeader *effect;
    ArachneActionEffectBody *effect_data;

    state = body->action_phase;
    direction = FACING_DIRECTION(actor->creature.facing);
    dir_x = dir_step_x[direction];
    dir_y = dir_step_y[direction];
    timer = (u16)body->action_timer - 1;
    body->action_timer = timer;

    switch (state) {
    case ARACHNE_ATTACK_BEGIN:
        action_actor = actor;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ARACHNE_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(action_actor, sprite, action_actor->creature.facing,
                                              ATTACK_ADJACENT_TILE);
            return;
        }
        position->velocity_x.v = (-dir_x) << 17;
        position->velocity_y.v = (-dir_y) << 17;
        position->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, arachne_move_direction_frames, actor->creature.facing);
        timer = 8;
        body->action_timer = timer;
        body->action_phase++;
        return;
    case ARACHNE_ATTACK_STEP_BACK:
        shifted_timer = timer << 16;
        if (shifted_timer > 0)
            return;
        position->velocity_x.v = position->velocity_y.v = 0;
        SELECT_VIEW_FRAMES(sprite, arachne_shoot_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case ARACHNE_ATTACK_SHOOT:
        if (((sprite->frame_index == ARACHNE_WEB_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 16;
            if (get_sprite_attachment_offset(sprite->source, sprite, &effect_offset, 0) == NULL) {
                effect_offset.vz = 0;
                effect_offset.vy = 0;
                effect_offset.vx = 0;
            }
            effect = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
            if (effect != NULL) {
                register_node(effect, build_linked_curved_wireframe_grid);
                effect->update_callback = dim_effect_after_delay;
                effect_data = NODE_BODY(effect);
                effect_data->origin.vx = position->x.w.i + effect_offset.vx;
                effect_data->origin.vy = position->y.w.i + effect_offset.vy;
                effect_data->origin.vz = position->z.w.i + effect_offset.vz;
                effect_data->color = COLOR_BRIGHT_GRAY;
                effect_data->expand_ticks_left = 8;
                effect_data->ground_delta =
                    sample_terrain_surface_height(tile_origin(sprite->tile_x + dir_x),
                                                  tile_origin(sprite->tile_y + dir_y), position->z.w.i - 128) -
                    position->z.w.i;
                effect_data->facing = actor->creature.facing;
            }
            body->action_phase++;
            return;
        }
        return;
    case ARACHNE_ATTACK_HIT:
        if (timer == 10) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            play_sound_if_enabled(AUDIO_ARACHNE_STRIKE);
        }
        if (body->action_timer > 0)
            return;
        body->action_timer = 8;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;
    case ARACHNE_ATTACK_RECOVER:
        if (timer > 0)
            return;
        SELECT_VIEW_FRAMES(sprite, arachne_move_direction_frames, actor->creature.facing);
        body->action_timer = state;
        body->action_phase = ARACHNE_ATTACK_RETURN;
        return;
    case ARACHNE_ATTACK_RETURN:
        position->velocity_x.v = ((tile_center(sprite->tile_x) << 16) - position->x.v) >> 1;
        position->velocity_y.v = ((tile_center(sprite->tile_y) << 16) - position->y.v) >> 1;
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) ||
            (body->action_timer <= 0)) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates == 0) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        return;
    default:
        return;
    }
}

enum {
    ARACHNE_SPELL_RELEASE_FRAME = 4,
    ARACHNE_SPELL_HOLD_TICKS = 32
};

/* Arachne starts its 32-tick release hold on a step to frame 4, a loop,
 * animation end or an offscreen update. */
void update_arachne_spell_cast(ActorRecord *body, ObjectPosition *position,
                               SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            cast_with_rows_and_advance(body, position, sprite, actor, ability, combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor,
                                dispatch_monster_actions_without_special_wait_on_level_up);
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
        advance_spell_pose(body, sprite, ARACHNE_SPELL_RELEASE_FRAME, ARACHNE_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, arachne_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor,
                                     dispatch_monster_actions_without_special_wait_on_level_up);
        return;
    }
}

/* The monster takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_arachne_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 direction;
    ObjectNodeHeader *owner_node;

    direction = FACING_DIRECTION(actor->creature.movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            dir_step_x[direction] << 18;
        position->velocity_y.v =
            dir_step_y[direction] << 18;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, arachne_reset_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = ACTOR_RECOIL_FALLBACK_TICKS;
        } else {
            timer = RECOIL_WAIT_FOR_ANIMATION;
        }
        body->action_timer = timer;
        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -=
            dir_step_x[direction] << 14;
        position->velocity_y.v -=
            dir_step_y[direction] << 14;
        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, arachne_reset_frames);
            return;
        } else {
            body->action_timer = 8;
            body->action_phase++;
        }
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;

            position->velocity_x.v = ((target_x - current_x) << 15) >> 1;
            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;

            position->velocity_y.v = ((target_y - current_y) << 15) >> 1;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        return;

    default:
        return;
    }
}

/* The defeat animation tests SpriteFrameState.frame_index while the sprite fades. */
#define ARACHNE_DEFEAT_LOOP_FRAME 2 /* Restart the defeat sequence for the current facing when this frame begins */

/* Fades and flashes the defeated actor, awards experience, clears tile occupancy, and unlinks it. */
void update_arachne_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 object_status;
    s32 stand_in;
    s32 direction_index;
    s32 fade_delta;
    s32 tile_mask;
    s16 timer;
    u8 x;
    u8 y;
    u8 *facing_frames_2;

    switch (body->action_phase) {
    case ACTOR_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase = ACTOR_DEFEAT_ANNOUNCE;
                        /* fallthrough */
    case ACTOR_DEFEAT_ANNOUNCE:
        object_status = actor->creature.property_flags;
        if (object_status & ACTOR_PARTY_MEMBER) {
            stand_in = object_status & ACTOR_STAND_IN;
            if (stand_in == 0) {
                announce_familiar_defeat(actor);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.word = COLOR_NEUTRAL;
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_PLAY_OUT:
        sprite->color.word += 0xFFF7F7F8;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->frameTable = arachne_wake_and_fade_direction_frames;
        body->action_data.halves.low = 0x80;
        body->action_timer = 0;
        direction_index = VIEW_DIRECTION(actor->creature.facing);
        facing_frames_2 = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames_2[direction_index], 0);
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_FADE_OUT:
        fade_delta = -0x80808;
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.word += fade_delta;
        if ((sprite->tpage_abr == BLEND_ADD) && ((u8)sprite->color.word < 0x40)) {
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->color.word = 0xF0F0F0;
        }
        body->action_timer--;
        if (body->action_timer >= 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        } else {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            timer = body->action_data.halves.low + 96;
            body->action_data.halves.low = timer;
            body->action_timer = timer >> 8;
        }
        if ((sprite->frame_index == ARACHNE_DEFEAT_LOOP_FRAME) && (sprite->flags & SPRITE_ANIM_STEPPED)) {
            u8 *facing_frames;

            direction_index = VIEW_DIRECTION(actor->creature.facing);
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite, facing_frames[direction_index], 0);
        }
        if ((u8)sprite->color.word < 0x11) {
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
            }
            distribute_experience_and_report_gains(actor);
            detach_record_and_update_slot_state(actor);
            x = sprite->tile_x;
            y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(x, y, tile_mask);
            unlink_entity_node(actor);
            NODE_MARK_REMOVE(actor);
        }
        return;
    default:
        return;
    }
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_arachne_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_arachne_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs dispatch_monster_actions_without_special_wait_on_level_up when it returns
 * nonzero.
 */
void update_arachne_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/* Keeps the monster asleep, passing its turns with a 1 in 8 chance to wake near the player, then plays its wake-up
 * frames and resumes its actions. */
void update_sleeping_arachne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *direction_anims;
            DungeonGlobalStatus *dungeon_status;

            direction_anims = arachne_sleep_direction_frames;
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
                update_carried_arachne(body, position, sprite, actor);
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
            SELECT_VIEW_FRAMES(sprite, arachne_wake_and_fade_direction_frames, actor->creature.facing);

            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        SELECT_VIEW_FRAMES(sprite, arachne_wake_and_fade_direction_frames, actor->creature.facing);

        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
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
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_arachne_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = arachne_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT: {
        u32 entity_flags;

        if (actor->creature.mp != 0) {

            SELECT_VIEW_FRAMES(sprite, arachne_reset_frames, actor->creature.facing);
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
            update_carried_arachne(body, position, sprite, actor);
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

        SELECT_VIEW_FRAMES(sprite, arachne_reset_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
    } break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        }

        return;
    }
}

/* Follow the carrier while the actor is lifted, restoring its frames if it is awake and has MP. Once set down,
 * resume its behavior unless a floor trap goes off. */
void update_carried_arachne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
            return;
        }
    } else if (sprite->frameTable == arachne_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, arachne_move_direction_frames, actor->creature.facing);
    }
}

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_arachne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_thrown_actor_travel(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        }
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_monster_actions_without_special_wait_on_level_up when it
 * returns nonzero.
 */
void settle_arachne_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/*
 * Runs update_actor_random_warp and installs dispatch_monster_actions_without_special_wait_on_level_up when it
 * returns nonzero.
 */
void update_arachne_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/*
 * Runs update_actor_fade_in and installs dispatch_monster_actions_without_special_wait_on_level_up when it returns
 * nonzero.
 */
void update_arachne_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite)) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/* ArachneActionEffectBody.dim_phase controls the lifetime of the web. */
enum ArachneWebPhase {
    ARACHNE_WEB_EXPAND = 0, /* Expand the web as its remaining expansion time falls to zero */
    ARACHNE_WEB_DIM = 1, /* Dim the lines on each update and remove the web when they are faint */
};

/* Waits for the effect delay, then dims its color until it can be removed. */
void dim_effect_after_delay(ArachneActionEffectBody *effect) {
    switch (effect->dim_phase) {
    case ARACHNE_WEB_EXPAND:
        effect->expand_ticks_left--;
        if (effect->expand_ticks_left > 0) {
            return;
        }
        effect->dim_phase++;
        return;

    case ARACHNE_WEB_DIM:
        if ((u8)effect->color < 0x11) {
            ObjectFlagBlock *flags = &object_flag_block;

            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            flags->flags |= OBJECT_REMOVE_PENDING;
            return;
        } else {
            effect->color += 0xFFEFEFF0;
            return;
        }
    }
}

/* The web renderer indexes the flattened rows of ArachneGridFrame.points. */
enum ArachneWebLayout {
    ARACHNE_WEB_COLUMN_MASK = 7, /* Wrap the next point of a ring back to its first column */
    ARACHNE_WEB_LAST_COLUMN = 7, /* Start each backward sweep at the final point of the row */
    ARACHNE_WEB_LAST_RING_OFFSET = 48, /* Start circular links at the last interior row and omit the end rows */
    ARACHNE_WEB_LAST_ROW_OFFSET = 56, /* First point of the last row */
    ARACHNE_WEB_POINT_COUNT = 64, /* Transform and project all points of the web together */
};

/* Projects the curved grids of linked effects and queues each line segment whose depth index is in range. */
s32 build_linked_curved_wireframe_grid(ArachneActionEffectBody *body, ObjectPosition *position,
                                       SpriteFrameState *unused_sprite) {
    ArachneGridFrame frame;
    s32 row_y;
    ArachneActionEffectBody *effect;
    s16 *vertex_depths;
    u16 *discarded_outputs;
    s16 *depth_base;
    s32 *xy_base;
    s32 *xy_row;
    s16 *ring_depth_row;
    s32 *vertical_xy_row;
    s32 *screen_xy;
    SVECTOR *point_base;
    s16 *vertical_depth_row;
    s32 *ring_xy;
    ProjectedLineG2 *line;
    DR_MODE *mode_packet;
    GpuContext *display;
    s32 row;
    s32 col;
    s32 ot_index;
    s32 sin_angle;
    s32 cos_angle;
    s32 addr_mask;
    GameWork *display_root = &g_game_work;

    /* Keep the depth index first when adding the ordering table base. */

    screen_xy = POINT_LIST_SCRATCH->screen_xy;
    vertex_depths = POINT_LIST_SCRATCH->depths;
    discarded_outputs = POINT_LIST_SCRATCH->gte_discard;
    addr_mask = OT_ADDRESS_MASK;

    for (;;) {
        SVECTOR *point;
        s32 angle;
        s32 point_offset;
        s16 *vertex_depth;
        s32 *xy;
        s16 *ring_depth;
        ObjectNodeHeader *next;

        frame.transform.source = &frame.points[0][0];
        frame.transform.destination = &frame.points[0][0];
        frame.transform.rotation.vy = 0;
        frame.transform.rotation.vz = body->facing - ANGLE_QUARTER_TURN;
        effect = body;
        /* BYTES: the original makes this test but the branch left no code; the statement inside is a stand-in that nothing reads. */
        if (screen_xy[0] && position) {
            row = 0;
        }
        frame.transform.rotation.vx = ((s16)ratan2(body->ground_delta, TILE_SIZE));
        row = 0;
grid_row:
        col = ARACHNE_WEB_LAST_COLUMN;
grid_loop:
        row_y = row * ((8 - effect->expand_ticks_left) << 4);
        point_base = &frame.points[0][0];
        point_offset = col << 3;
        point_offset += row << 6;
        /* BYTES: Indexing the grid by row and column changes the point address. */
        point = (SVECTOR *)((u8 *)point_base + point_offset);

        point->vy = row_y / 8;
        angle = col * (ANGLE_FULL_TURN / ARACHNE_WEB_COLUMNS);
        sin_angle = rsin(angle);
        point->vx = (sin_angle * rsin(((point->vy << 16) >> 12) + ANGLE_HALF_TURN)) >> 18;
        cos_angle = rcos(angle);
        point->vz = (cos_angle * rsin(((point->vy << 16) >> 12) + ANGLE_HALF_TURN)) >> 18;
        col--;
        if (col >= 0) {
            goto grid_loop;
        }
        row++;
        if (row < ARACHNE_WEB_ROWS) {
            goto grid_row;
        }

        frame.transform.count = ARACHNE_WEB_POINT_COUNT;
        frame.transform.translation = effect->origin;
        frame.transform.rotation_mode = VERTEX_ROT_X_THEN_Y_THEN_Z;
        transform_rotated_vertices(&frame.transform);

        RotTransPersN(&frame.points[0][0], (DVECTOR *)screen_xy, (u16 *)vertex_depths, discarded_outputs,
                      discarded_outputs, frame.transform.count);
        row = ARACHNE_WEB_LAST_ROW_OFFSET;
        vertical_xy_row = screen_xy + ARACHNE_WEB_LAST_ROW_OFFSET;
        vertical_depth_row = vertex_depths + ARACHNE_WEB_LAST_ROW_OFFSET;
        while (row > 0) {
            col = ARACHNE_WEB_LAST_COLUMN;
            xy = vertical_xy_row + ARACHNE_WEB_LAST_COLUMN;
            vertex_depth = vertical_depth_row + ARACHNE_WEB_LAST_COLUMN;
            while (col >= 0) {
                ot_index = (vertex_depth[0] + vertex_depth[-ARACHNE_WEB_COLUMNS]) >> 3;
                if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
                    display = display_root->draw_buffer;
                    line = display->packetCursor;
                    display->packetCursor = line + 1;

                    display = display_root->draw_buffer;
                    mode_packet = display->packetCursor;
                    display->packetCursor = mode_packet + 1;

                    SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);

                    line->color0 = effect->color;
                    line->color1 = effect->color;
                    SetLineG2(line);
                    SetSemiTrans(line, GPU_SEMITRANS_ON);

                    line->xy0 = xy[0];
                    line->xy1 = xy[-ARACHNE_WEB_COLUMNS];

                    line->tag =
                        (line->tag & OT_LENGTH_MASK) |
                        ((*(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE))) & addr_mask);
                    OT_SETADDR(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE), line,
                               -0x1000000, addr_mask);

                    mode_packet->tag =
                        (mode_packet->tag & OT_LENGTH_MASK) |
                        ((*(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE))) & addr_mask);
                    OT_SETADDR(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE), mode_packet,
                               OT_LENGTH_MASK, addr_mask);
                }
                xy--;
                vertex_depth--;
                col--;
            }
            vertical_depth_row -= ARACHNE_WEB_COLUMNS;
            vertical_xy_row -= ARACHNE_WEB_COLUMNS;
            row -= ARACHNE_WEB_COLUMNS;
        }

        row = ARACHNE_WEB_LAST_RING_OFFSET;
        xy_row = screen_xy + ARACHNE_WEB_LAST_RING_OFFSET;
        ring_depth_row = vertex_depths + ARACHNE_WEB_LAST_RING_OFFSET;
        while (row > 0) {
            depth_base = ring_depth_row;
            ring_xy = xy_row + ARACHNE_WEB_LAST_COLUMN;
            xy_base = xy_row;
            col = ARACHNE_WEB_LAST_COLUMN;
            ring_depth = ring_depth_row + ARACHNE_WEB_LAST_COLUMN;
            while (col >= 0) {
                s32 next_col = (col + 1) & ARACHNE_WEB_COLUMN_MASK;
                ot_index = (ring_depth[0] + depth_base[next_col]) >> 3;
                if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
                    display = display_root->draw_buffer;
                    line = display->packetCursor;
                    display->packetCursor = line + 1;

                    display = display_root->draw_buffer;
                    mode_packet = display->packetCursor;
                    display->packetCursor = mode_packet + 1;

                    SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);

                    line->color0 = effect->color;
                    line->color1 = effect->color;
                    SetLineG2(line);
                    SetSemiTrans(line, GPU_SEMITRANS_ON);

                    line->xy0 = ring_xy[0];
                    line->xy1 = xy_base[next_col];

                    line->tag =
                        (line->tag & OT_LENGTH_MASK) |
                        ((*(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE))) & addr_mask);
                    OT_SETADDR(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE), line,
                               -0x1000000, addr_mask);

                    mode_packet->tag =
                        (mode_packet->tag & OT_LENGTH_MASK) |
                        ((*(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE))) & addr_mask);
                    OT_SETADDR(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE), mode_packet,
                               OT_LENGTH_MASK, addr_mask);
                }
                ring_xy--;
                ring_depth--;
                col--;
            }
            xy_row -= ARACHNE_WEB_COLUMNS;
            ring_depth_row -= ARACHNE_WEB_COLUMNS;
            row -= ARACHNE_WEB_COLUMNS;
        }

        next = NODE_HEADER(body)->chain_next;
        if (next == NULL) {
            break;
        }
        body = NODE_BODY(next);
        position = next->position;
    }
    return 0;
}

/* Draws the visible sprites of the linked chain, all with the same vertical vertex offset. */
s32 project_arachne_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position,
                                 SpriteFrameState *sprite) {
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = arachne_sprite_vertex_y_offset;

        if (!(sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(payload, position, sprite, sprite->depth_bias);
        }

        next_node = NODE_HEADER(payload)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        payload = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/* Transforms line endpoints and queues colored line and drawing-mode packets at the adjusted depth. */
void transform_and_queue_line_packets(ArachneLineSegmentBody *endpoints, ObjectPosition *position,
                                      SpriteFrameState *sprite, s16 depth_bias) {
    GpuContext *draw_context;
    FlatLinePacket *line_packet;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *draw_packet;
    GameWork *work_base;
    GpuContext *context;
    SVECTOR *start_vertex;
    s32 *depth_cue;
    s32 *transform_flags;
    u16 render_flags;
    u16 sprite_flags;
    u16 coordinate;
    s32 color_word;
    u16 end_z;
    s32 depth_index;
    MATRIX matrix;

    work_base = &g_game_work;
    scratch->ordering_table = &work_base->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    depth_cue = &scratch->depth_cue;
    transform_flags = &scratch->gte_flag;
    start_vertex = &scratch->vertices[0];

    sprite_flags = sprite->flags;
    context = work_base->draw_buffer;
    scratch->render_flags = sprite_flags;
    line_packet = context->packetCursor;
    context->packetCursor = line_packet + 1;

    coordinate = endpoints->first.x;
    scratch->vertices[0].vx = scratch->vertices[2].vx = coordinate;
    coordinate = endpoints->second.x;
    scratch->vertices[1].vx = scratch->vertices[3].vx = coordinate;
    coordinate = endpoints->first.y;
    scratch->vertices[0].vy = scratch->vertices[2].vy = coordinate;
    coordinate = endpoints->second.y;
    scratch->vertices[1].vy = scratch->vertices[3].vy = coordinate;
    coordinate = endpoints->first.z;
    scratch->vertices[0].vz = scratch->vertices[2].vz = coordinate;
    end_z = endpoints->second.z;
    work_base = &g_game_work;
    scratch->vertices[1].vz = scratch->vertices[3].vz = end_z;
    depth_index = RotAverage4(start_vertex, &scratch->vertices[1],
                              &scratch->vertices[2], &scratch->vertices[3],
                              &line_packet->first_xy, &line_packet->second_xy,
                              &line_packet->first_xy, &line_packet->second_xy,
                              depth_cue, transform_flags);
    depth_index = depth_index - depth_bias - 6;
    scratch->ot_index = depth_index;
    render_flags = scratch->render_flags;

    if (render_flags & SPRITE_SET_SEMI_TRANS) {
        u8 color_code;
        if (render_flags & SPRITE_SEMI_TRANS) {
            color_code = sprite->color.c.cd | GPU_CODE_SEMI_TRANS;
        } else {
            color_code = sprite->color.c.cd & ~GPU_CODE_SEMI_TRANS;
        }
        sprite->color.c.cd = color_code;
    }

    color_word = sprite->color.word;
    line_packet->tag.len = GPU_LINE_F2_LENGTH;
    line_packet->color.word = color_word;
    line_packet->color.c.cd = GPU_LINE_F2;
    render_flags = scratch->render_flags;
    if (render_flags & SPRITE_SET_SEMI_TRANS) {
        s32 line_code = render_flags & SPRITE_SEMI_TRANS;
        if (line_code) {
            line_code = GPU_LINE_F2 | GPU_CODE_SEMI_TRANS;
        } else {
            line_code = GPU_LINE_F2;
        }
        line_packet->color.c.cd = line_code;
    }

    addPrim(&scratch->ordering_table[scratch->ot_index], line_packet);

    draw_context = work_base->draw_buffer;
    draw_packet = draw_context->packetCursor;
    draw_context->packetCursor = draw_packet + 1;
    SetDrawMode(draw_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);

    addPrim(&scratch->ordering_table[scratch->ot_index], draw_packet);

    PopMatrix();
}

/* Traverses linked effect nodes and projects each node's line endpoints into render packets. */
s32 queue_line_packets_for_node_chain(ArachneLineSegmentBody *body, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    ArachneLineSegmentBody *chain_body = body;
    ObjectNodeHeader *next_node;

    for (;;) {
        transform_and_queue_line_packets(chain_body, position, sprite, 0);
        next_node = NODE_HEADER(chain_body)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        chain_body = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/*
 * Decrements the 16-bit lifetime and sets local and global removal flags when the signed result is
 * zero or negative.
 */
void count_down_lifetime_and_flag_removal(ArachneLineSegmentBody *segment) {
    segment->ticks--;
    if (segment->ticks <= 0) {
        NODE_MARK_REMOVE(segment);
    }
}

/* Values of WireframeSphereBody.phase. */
enum ArachneSpherePhase {
    /* Spread the rings from one pole to form the wire sphere and hold it until fewer than 22 ticks remain */
    ARACHNE_SPHERE_OPEN = 0,
    ARACHNE_SPHERE_CLOSE = 1, /* The rings close toward the opposite pole during the last 20 ticks */
    /* The unused case skips vertex setup but would still emit line segments using the local vertex array */
    ARACHNE_SPHERE_SKIP_VERTEX_BUILD = 2,
};

/* The vertices array stores a ring of sector points at each latitude of the sphere. */
enum ArachneSphereGeometry {
    ARACHNE_SPHERE_LAST_SECTOR = 5, /* Join this last vertex to the first vertex on the same ring */
    ARACHNE_SPHERE_SECTORS = 6, /* Place this many vertices around each latitude */
    ARACHNE_SPHERE_LAST_INNER_RING = 8, /* Begin working back from the row just inside the closing pole */
    ARACHNE_SPHERE_LAST_RING = 9, /* Anchor the closing angles here and stop short of this row when linking forward */
    ARACHNE_SPHERE_RINGS = 10, /* Allocate and compute a row of points for each latitude, including the ends */
};

/* Builds opening and closing spherical wireframe segments and expires the effect when its timer runs out. */
void build_animated_spherical_wireframe(WireframeSphereBody *effect, ObjectPosition *origin, SpriteFrameState *sprite) {
    s16 ring_angles[ARACHNE_SPHERE_RINGS];
    ArachneVertex vertices[ARACHNE_SPHERE_RINGS][ARACHNE_SPHERE_SECTORS];
    s16 i;
    s16 j;
    s16 k;
    s16 ring_radius;
    s32 radius;
    s32 scale;
    s32 angle_sine;
    ObjectNodeHeader *object;
    ArachneLineSegmentBody *line;
    SpriteFrameState *render;
    ObjectPosition *position;

    switch (effect->phase) {
    case ARACHNE_SPHERE_OPEN:
        scale = 0x1E;
        ring_angles[0] = -effect->angular_progress + ANGLE_QUARTER_TURN;
        for (i = 1; i < ARACHNE_SPHERE_RINGS; i++) {
            ring_angles[i] = ring_angles[i - 1] + 0xCC;
            if (ring_angles[i] > ANGLE_QUARTER_TURN) {
                ring_angles[i] = ANGLE_QUARTER_TURN;
            }
        }
        for (i = 0; i < ARACHNE_SPHERE_RINGS; i++) {
            for (j = 0; j < ARACHNE_SPHERE_SECTORS; j++) {
                angle_sine = rsin(ring_angles[i]);
                radius = scale;
                vertices[i][j].z = (radius * angle_sine) >> 12;
                ring_radius = (radius * rcos(ring_angles[i])) >> 12;
                vertices[i][j].x = (ring_radius * rcos(j * 682)) >> 12;
                vertices[i][j].y = (ring_radius * rsin(j * 682)) >> 12;
            }
        }
        effect->angular_progress += 0x64;
        if (effect->angular_progress >= ANGLE_HALF_TURN) {
            effect->angular_progress = ANGLE_HALF_TURN;
        }
        if (effect->ticks_remaining < 22) {
            effect->angular_progress = 0;
            effect->phase++;
        }
        break;
    case ARACHNE_SPHERE_CLOSE:
        scale = 0x1E;
        ring_angles[ARACHNE_SPHERE_LAST_RING] = -effect->angular_progress + ANGLE_QUARTER_TURN;
        for (i = ARACHNE_SPHERE_LAST_INNER_RING; i != 0; i--) {
            ring_angles[i] = ring_angles[i + 1] - 0xCC;
            if (ring_angles[i] < -ANGLE_QUARTER_TURN) {
                ring_angles[i] = -ANGLE_QUARTER_TURN;
            }
        }
        for (i = 0; i < ARACHNE_SPHERE_RINGS; i++) {
            for (j = 0; j < ARACHNE_SPHERE_SECTORS; j++) {
                angle_sine = rsin(ring_angles[i]);
                radius = scale;
                vertices[i][j].z = (radius * angle_sine) >> 12;
                ring_radius = (radius * rcos(ring_angles[i])) >> 12;
                vertices[i][j].x = (ring_radius * rcos(j * 682)) >> 12;
                vertices[i][j].y = (ring_radius * rsin(j * 682)) >> 12;
            }
        }
        effect->angular_progress += 0x64;
        if (effect->angular_progress >= ANGLE_HALF_TURN) {
            effect->angular_progress = ANGLE_HALF_TURN;
        }
        break;
    case ARACHNE_SPHERE_SKIP_VERTEX_BUILD:
        break;
    }
    for (k = 0; k < ARACHNE_SPHERE_SECTORS; k++) {
        for (j = 0; j < ARACHNE_SPHERE_LAST_RING; j++) {
            object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (object != NULL) {
                line = NODE_BODY(object);
                line->ticks = 1;
                line->total_ticks = 1;
                object->update_callback = count_down_lifetime_and_flag_removal;
                register_node(object, &queue_line_packets_for_node_chain);
                render = object->sprite;
                render->tpage_abr = BLEND_ADD;
                render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                position = object->position;
                position->x.v = origin->x.v;
                position->y.v = origin->y.v;
                position->z.v = origin->z.v;
                render = object->sprite;
                render->scale_x = render->scale_y = ONE;
                render->color.c.r = sprite->color.c.r;
                render->color.c.g = sprite->color.c.g;
                render->color.c.b = sprite->color.c.b;
                line->first.x = vertices[j + 1][k].x;
                line->first.y = vertices[j + 1][k].y;
                line->first.z = vertices[j + 1][k].z;
                line->second.x = vertices[j][k].x;
                line->second.y = vertices[j][k].y;
                line->second.z = vertices[j][k].z;
            }
        }
    }
    for (j = 1; j < ARACHNE_SPHERE_LAST_RING; j++) {
        for (k = 0; k < ARACHNE_SPHERE_SECTORS; k++) {
            object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (object != NULL) {
                line = NODE_BODY(object);
                line->ticks = 1;
                line->total_ticks = 1;
                object->update_callback = count_down_lifetime_and_flag_removal;
                register_node(object, &queue_line_packets_for_node_chain);
                render = object->sprite;
                render->tpage_abr = BLEND_ADD;
                render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                position = object->position;
                position->x.v = origin->x.v;
                position->y.v = origin->y.v;
                position->z.v = origin->z.v;
                render = object->sprite;
                render->scale_x = render->scale_y = ONE;
                render->color.c.r = sprite->color.c.r;
                render->color.c.g = sprite->color.c.g;
                render->color.c.b = sprite->color.c.b;
                if (k != ARACHNE_SPHERE_LAST_SECTOR) {
                    line->first.x = vertices[j][k + 1].x;
                    line->first.y = vertices[j][k + 1].y;
                    line->first.z = vertices[j][k + 1].z;
                } else {
                    line->first.x = vertices[j][0].x;
                    line->first.y = vertices[j][0].y;
                    line->first.z = vertices[j][0].z;
                }
                line->second.x = vertices[j][k].x;
                line->second.y = vertices[j][k].y;
                line->second.z = vertices[j][k].z;
            }
        }
    }
    if (--effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a gray spherical wireframe effect offset vertically from the supplied position. */
void create_wireframe_sphere_effect(ActorRecord *source, ObjectPosition *spawn_pos, SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *effect;
    SpriteFrameState *render_part;
    ObjectPosition *position;
    WireframeSphereBody *sphere;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (effect != NULL) {
        sphere = NODE_BODY(effect);
        sphere->ticks_remaining = 74;
        sphere->source_timer = source->action_timer;
        sphere->angular_progress = 0;
        effect->update_callback = build_animated_spherical_wireframe;
        register_node(effect, project_sprite_chain);
        render_part = effect->sprite;
        render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_part->tpage_abr = BLEND_ADD;
        render_part->flags |= SPRITE_HIDDEN;
        position = effect->position;
        position->x.v = spawn_pos->x.v;
        position->y.v = spawn_pos->y.v;
        position->z.v = spawn_pos->z.v + (-0x180000);
        render_part = effect->sprite;
        render_part->scale_x = render_part->scale_y = ONE;
        render_part->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_part->color.c.r = COLOR_NEUTRAL_LEVEL;
        render_part->color.c.g = COLOR_NEUTRAL_LEVEL;
    }
}

/* Puts the monster into the replacement state with no turns left; once the choosing is over and no dungeon activity
 * is pending, clears its handler and counts a pending action. */
void wait_to_begin_arachne_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                       SpriteFrameState *unused_sprite, ActorRecord *actor) {
    s32 replacement_action = MONSTER_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    body->action_callback.handler = wait_to_begin_arachne_replacement;
    body->action_id = replacement_action;
    body->action_phase = ACTOR_REPLACE_DELAY;
    actor->creature.pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = replacement_action;
        body->action_phase = ACTOR_REPLACE_DELAY;
        entity_load_phase = ENTITY_LOAD_BEGIN;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* Advances the transition sprite, then restores the view tint to neutral and removes the effect. */
void update_arachne_overlay_then_restore_tint(MonsterTintTransition *entity, ObjectPosition *unused_position,
                                              SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;
    u16 elapsed_ticks;

    if (entity->phase == MONSTER_TINT_PLAY_OVERLAY) {
        arachne_transition_sprite_source[0] = sprite->source;
        advance_sprite_animation_and_textures(sprite);

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(entity));
            entity->ticks = 16;
            entity->phase++;
        }

        elapsed_ticks = entity->ticks++;
        if ((elapsed_ticks & 7) == 0) {
            arachne_sprite_vertex_y_offset++;
            return;
        }
    } else {
        game_work->view.tint.parts.r += (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.r) / entity->ticks;
        game_work->view.tint.parts.g += (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.g) / entity->ticks;
        game_work->view.tint.parts.b += (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.b) / entity->ticks;

        entity->ticks--;
        if (entity->ticks <= 0) {
            NODE_MARK_REMOVE(entity);
        }
    }
}

/* Load Arachne's transition images, tint the view, play the overlay and replace the actor. load_and_replace_actor
 * always returns NULL here, so the last phases, which would restore the new actor's facing, never run. */
void update_arachne_replacement(ActorRecord *body, ObjectPosition *position,
                                SpriteFrameState *sprite, ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 cue_seek_done;
    CVECTOR *target_color;
    GameWork *game_work = &g_game_work;
    SpriteFrameState *new_sprite;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    ActorRecord *new_actor;

    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(&arachne_image_commands, arachne_image_load_done, IMAGE_QUEUE_READ);
        body->tail.scratch.arachne.unk_AC = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
        return;
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (arachne_image_load_done[0] == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(&arachne_image_commands, arachne_image_load_done, IMAGE_EXECUTE_STREAM);
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        arachne_cue_seek_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, arachne_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 16;
        body->action_phase++;
        create_wireframe_sphere_effect(body, position, sprite);
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            cue_seek_done = arachne_cue_seek_done[0];
            body->action_timer = previous_ticks;
            if (cue_seek_done == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[get_actor_element_index(actor)];
        game_work->view.tint.parts.r +=
            (target_color->r - game_work->view.tint.parts.r) / body->action_timer;
        game_work->view.tint.parts.g +=
            (target_color->g - game_work->view.tint.parts.g) / body->action_timer;
        game_work->view.tint.parts.b +=
            (target_color->b - game_work->view.tint.parts.b) / body->action_timer;
        return;
    case ACTOR_REPLACE_CREATE_OVERLAY: {
        s16 effect_index;

        node = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = update_arachne_overlay_then_restore_tint;
        register_node(node, project_arachne_sprite_chain);
        body->tail.scratch.arachne.effect = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        arachne_sprite_vertex_y_offset = -12;
        node->position->z.v = position->z.v;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % REPLACEMENT_EFFECT_COUNT;
        }
        select_record_entry_and_value(
            effect_sprite, dungeon_resource_buffer.image_pack + arachne_transition_effect_offsets[effect_index], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = body->tail.scratch.arachne.effect;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_timer = 16;
            body->action_phase++;
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
            unlink_entity_node(actor);
            node = NODE_HEADER(actor);
            /* Active node dispatch tests the sign bit of this callback word. */
            *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, arachne_transition_sprite_source[0],
                                               arachne_sprite_vertex_y_offset, &monster_replacement_complete) == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        return;
    case ACTOR_REPLACE_LOAD_NEW:
        actor->creature.target = load_and_replace_actor(sprite, actor);
        if (actor->creature.target == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        actor->creature.target->creature.facing = actor->creature.facing;
        new_actor = actor->creature.target;
        new_sprite = NODE_HEADER(new_actor)->sprite;
        direction = VIEW_DIRECTION(new_actor->creature.facing);
        direction_frames = new_sprite->frameTable;
        set_sprite_group_frame(new_sprite, direction_frames[direction], new_sprite->frame_index);
        new_sprite->flags &= ~SPRITE_FLIP_X;
    /* fallthrough */
    case ACTOR_REPLACE_FINISH:
        if (--body->action_timer > 0) {
            return;
        }
        actor->creature.target->creature.facing = actor->creature.action_param;
        NODE_MARK_REMOVE(body);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.pending_turn_updates = 0;
        return;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_monster_actions_without_special_wait_on_level_up when it
 * returns positive.
 */
void update_arachne_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/* Returns the monster to its normal behavior once it has landed, hovering again if it can.
 */
void finish_arachne_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}
