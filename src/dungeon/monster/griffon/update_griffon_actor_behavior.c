#include "shared/direction.h"
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "shared/object_node.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Griffon actor spawning, movement, attacks, and sprite transition effects. */
#include "dungeon/monster/griffon.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "engine/cd.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state_ids.h"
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

ActorRecord *(*const griffon_spawn_entry)(s16 kind_flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_griffon;
void (*const griffon_update_entry)(ActorRecord *entity, ObjectPosition *motion,
                                   SpriteFrameState *sprite) = update_griffon_motion_and_facing;

/* Creates Griffon at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_griffon(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;

    actor = NULL;
    node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_griffon_motion_and_facing;
        actor->creature.species = MONSTER_GRIFFON;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = griffon_direction_frames;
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
                    sprite->frameTable = griffon_sleep_direction_frames;
                }
            }
        }

        init_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = update_griffon_turn;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_griffon_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler update_callback;
    ActorRecord *entity_base = entity;
    s16 previous_turn_updates;
    s32 view_direction;
    s16 direction_index;
    s16 direction_copy;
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
    u8 *frame_table;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = entity->action_callback.handler;
        if (callback == update_griffon_turn) {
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
    griffon_behavior_handlers[entity->action_id](entity, position, sprite, entity);

    if (previous_turn_updates != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, position, sprite, entity);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        view_direction = VIEW_DIRECTION(entity->creature.facing);
        direction_index = view_direction;
        direction_copy = view_direction;
        if (entity->sprite_direction != direction_copy) {
            frame_table = sprite->frameTable;
            if (frame_table != NULL) {
                set_sprite_group_frame(sprite,
                                       frame_table[direction_copy],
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
                ground_height = (sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                               tile_center(sprite->tile_y),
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

/* Selects movement, attacks, and spells from actor status and creates sprite effects during idle
 * animation. */
void update_griffon_turn(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite_or_node,
                         ActorRecord *actor_data) {
    void *effect_source;
    void *new_node;
    ObjectNodeHeader *effect_node;
    ActorRecord *child;
    SpriteFrameState *sprite;
    s32 tint;
    SpriteSourceEntry *effect_frame;
    u16 facing_flags;
    SVECTOR effect_offset;
    s8 room_id;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_griffon_stored_path(actor, position, sprite_or_node, actor_data);
        return;
    }

    if (actor_data->creature.mp == 0) {
        begin_actor_out_of_mp(actor, position, sprite_or_node, actor_data);
        if (sprite_or_node->frameTable == griffon_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite_or_node, griffon_reset_direction_frames, actor_data->creature.facing);
        return;
    }

    if (actor_data->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite_or_node->frameTable == griffon_sleep_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = NULL;
            actor_data->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(actor, position, sprite_or_node, griffon_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor_data->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite_or_node, actor_data);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {
            select_view_frames_if_changed(sprite_or_node, actor_data, griffon_direction_frames);
            actor->action_id = ACTOR_STATE_NO_OP;
        }

        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor_data->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, position, sprite_or_node, griffon_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor_data->creature.state_flags & ACTOR_LIFTED) {

            begin_carried_actor_state(actor, position, sprite_or_node, actor_data);
            update_carried_griffon(actor, position, sprite_or_node, actor_data);
            SELECT_VIEW_FRAMES(sprite_or_node, griffon_alt_direction_frames, actor_data->creature.facing);
            return;
        }

        if (can_entity_gain_level(actor_data) != 0) {
            if (apply_pending_actor_level_up(actor, position, sprite_or_node, actor_data) != 0) {
                wait_to_begin_griffon_replacement(actor, position, sprite_or_node, actor_data);
            }
        }
    }

    room_id = ((s8)find_active_room_at_tile(sprite_or_node->tile_x, sprite_or_node->tile_y));
    sprite_or_node->room_index = room_id;

    if (actor_data->creature.pending_turn_updates > 0) {

        if (actor_data->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if ((sprite_or_node->tile_x == reference_tile_object.tile_x &&
             sprite_or_node->tile_y == reference_tile_object.tile_y)) {
            choose_griffon_move(actor, position, sprite_or_node, actor_data);
            return;
        }
        if (!action_pending(actor_data)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(
                        actor_data, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_griffon_turn_choice(actor, position, sprite_or_node, 0) == 0) {
                return;
            }
            actor_data->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!action_pending(actor_data)) {
                choose_griffon_move(actor, position, sprite_or_node, actor_data);
                return;
            }
        }

        switch (actor_data->creature.action_flags & ACTOR_ACTION_CODE_MASK) {

        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_griffon_attack(actor, position, sprite_or_node, actor_data) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_griffon_attack(actor, position, sprite_or_node, actor_data);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3: {
            s16 facing;

            facing = get_rounded_facing_and_rounding_flag(sprite_or_node->tile_x, sprite_or_node->tile_y,
                                                          reference_tile_object.tile_x, reference_tile_object.tile_y,
                                                          &facing_flags);
            actor_data->creature.facing = facing;
            if (primary_actor_record->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(actor, position, sprite_or_node, griffon_alt_direction_frames,
                                         update_griffon_turn);
                return;
            }
        }

        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor_data);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(actor, position, sprite_or_node, griffon_alt_direction_frames,
                                     update_griffon_turn);
            return;

        default:
            choose_griffon_move(actor, position, sprite_or_node, actor_data);
            return;
        }
    }

    if (!(actor_data->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        if ((room_id < 0) || !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
            if (!(actor_data->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite_or_node->tile_x, sprite_or_node->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor_data->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite_or_node->tile_x, sprite_or_node->tile_y, reference_tile_object.tile_x,
                        reference_tile_object.tile_y, &facing_flags);
                }
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite_or_node->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }

    if ((sprite_or_node->frameTable != griffon_direction_frames) &&
        (sprite_or_node->frameTable != griffon_alt_direction_frames)) {
        SELECT_VIEW_FRAMES(sprite_or_node, griffon_direction_frames, actor_data->creature.facing);
        actor->tail.scratch.griffon.animation_timer = 1;
    } else if (sprite_or_node->flags & SPRITE_ANIM_DONE) {
        u8 *facing_frames;
        s16 anim_timer = --actor->tail.scratch.griffon.animation_timer;
        if (anim_timer < 0) {
            actor->tail.scratch.griffon.animation_timer = (rand() & 0x1F) + 0x20;
        }
        if (actor->tail.scratch.griffon.animation_timer < 2) {
            sprite_or_node->frameTable = griffon_direction_frames;
        } else {
            sprite_or_node->frameTable = griffon_alt_direction_frames;
        }
        facing_frames = sprite_or_node->frameTable;
        select_sprite_entry(sprite_or_node,
                            facing_frames[VIEW_DIRECTION(actor_data->creature.facing)],
                            0);
    }

    if (!get_sprite_attachment_offset(sprite_or_node->source, sprite_or_node, &effect_offset, 1)) {
        return;
    }
    if (sprite_or_node->frameTable != griffon_direction_frames) {
        return;
    }

    new_node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    actor->action_work.effect_node = new_node;
    /* sprite_or_node now holds the new node, for the null test. */
    sprite_or_node = new_node;
    effect_node = new_node;
    if (sprite_or_node == NULL) {
        return;
    }
    register_node(effect_node, project_sprite_chain);
    tint = COLOR_NEUTRAL;
    effect_node->update_callback = update_sprite_removing_when_flagged;
    effect_node->position->x.w.i =
        position->x.w.i + effect_offset.vx;
    effect_node->position->y.w.i =
        position->y.w.i + effect_offset.vy;
    effect_node->position->z.w.i =
        position->z.w.i + effect_offset.vz;
    sprite = effect_node->sprite;
    effect_frame = &secondary_sprite;
    child = NODE_BODY(effect_node);
    child->action_phase = 0;
    sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
    sprite->color.word = tint;
    sprite->frame_entry = effect_frame;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    effect_source = effect_frame->source;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    sprite->source = effect_source;
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_griffon_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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

    select_view_frames_if_changed(sprite, actor, griffon_move_direction_frames);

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
        begin_griffon_hop_to_tile(body, position, sprite, actor);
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

void choose_griffon_move(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_griffon_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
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
 * from griffon_hop_start_direction_frames.
 */
void begin_griffon_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u8 *directionTable;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    directionTable = griffon_hop_start_direction_frames;
    SELECT_VIEW_FRAMES(sprite, directionTable, actor->creature.facing);
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_griffon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        SELECT_VIEW_FRAMES(sprite, griffon_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}

/* Once it can claim the action slot, puts the monster into the attack state, facing its way, and prepares the
 * strike, spending one turn update. */
void begin_griffon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, griffon_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_griffon_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_griffon_move(entity, position, sprite, entity);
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
        choose_griffon_move(entity, position, sprite, entity);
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
 * Moves Griffon to its tile; on arrival spends MP, advances status timers and, unless a floor trap goes off, resumes
 * its behavior. Fast turns keep it on the ground.
 */
void walk_griffon_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = &update_griffon_turn;
        body->height_offset.value = 0;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = 0;
    }
}

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void update_griffon_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height_offset;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 actor_flags;
    u16 facing_flags;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->tail.scratch.griffon.move_ticks = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->tail.scratch.griffon.move_ticks;
        body->height_offset.value -= body->action_data.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            pos_x = position->x.w.i;
            target_x <<= TILE_SHIFT;
            pos_x -= TILE_SIZE / 2;

            position->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = position->y.w.i;
            pos_y -= TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - pos_y) << 16) /
                body->tail.scratch.griffon.move_ticks;

            body->action_data.height =
                (-rsin(body->tail.scratch.griffon.move_ticks * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }

        height_offset = body->height_offset.value;
        arc_offset = body->action_data.height;
        height_offset += arc_offset;
        next_move_ticks = --body->tail.scratch.griffon.move_ticks;
        body->height_offset.value = height_offset;
        if (next_move_ticks >= 0) {
            break;
        }

        body->height_offset.value = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_phase++;
        break;
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, griffon_landing_direction_frames, actor->creature.facing);

            body->action_phase++;
        }
        break;
    }
    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
    advance_status_timers(actor);

    dungeon_status = &g_dungeon_status;
    if (dungeon_status->activity_counts.parts.pending_movement_count != 0) {
        dungeon_status->activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->creature.state_flags;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (action_pending(actor)) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->creature.facing =
                get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                     reference_tile_object.tile_y, &facing_flags);
        }
    }

    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_griffon_turn;
        on_actor_status_updated(actor);
    }
}

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_griffon_turn;
    }
}

/* ActorRecord.action_phase of the attack. */
enum GriffonAttackPhase {
    GRIFFON_ATTACK_BEGIN = 0, /* start backwards; off screen go to STRIKE, which then does the damage at once */
    GRIFFON_ATTACK_DRAW_BACK = 1, /* slow down, wait for the end of the frames */
    GRIFFON_ATTACK_WIND_UP = 2, /* wait for the end of the next frames */
    GRIFFON_ATTACK_STRIKE = 3, /* jump at the target, do the damage, return, spend MP, give control back */
};

/* Frame cues for the airborne attack of Griffon. */
enum GriffonAttackFrame {
    GRIFFON_HIT_FRAME = 3, /* Apply damage when the attack animation reaches the hit frame */
    GRIFFON_RETURN_FRAME = 5, /* Set horizontal velocity to reach the center of the starting tile */
};

/* Animates a backward step and forward attack, applies damage, then recenters the actor and spends MP. */
void update_griffon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_offset;
    s32 vertical_speed;

    switch (body->action_phase) {
    case GRIFFON_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = GRIFFON_ATTACK_STRIKE;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            return;
        }

        direction_offset = (FACING_DIRECTION(actor->creature.facing) + DIRECTION_COUNT / 2) % DIRECTION_COUNT;
        position->velocity_x.v =
            dir_step_x[direction_offset] * 3 << 16;
        position->velocity_y.v =
            dir_step_y[direction_offset] * 3 << 16;
        position->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, griffon_alt_direction_frames, actor->creature.facing);

        body->action_timer = 0;
        body->action_phase++;
        return;

    case GRIFFON_ATTACK_DRAW_BACK:
        position->velocity_x.v -= position->velocity_x.v >> 2;
        position->velocity_y.v -= position->velocity_y.v >> 2;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_attack_wind_up_direction_frames, actor->creature.facing);

        body->action_timer = 4;
        body->action_phase++;
        return;

    case GRIFFON_ATTACK_WIND_UP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        SELECT_VIEW_FRAMES(sprite, griffon_attack_strike_direction_frames, actor->creature.facing);
        body->action_timer = 20;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;

        body->action_phase++;
        return;

    case GRIFFON_ATTACK_STRIKE:
        vertical_speed = position->velocity_z.v;
        body->action_timer--;
        if (body->action_timer < 12) {
            vertical_speed += 0x1400;
        } else {
            vertical_speed += 0x20000;
        }
        position->velocity_z.v = vertical_speed;
        body->height_offset.value += vertical_speed;

        if (body->action_timer == 17) {
            direction_offset = FACING_DIRECTION(actor->creature.facing);
            position->velocity_x.v =
                (dir_step_x[direction_offset] * 3 << 16) + ((dir_step_x[direction_offset] * 3 << 16) >> 2);
            position->velocity_y.v =
                (dir_step_y[direction_offset] * 3 << 16) + ((dir_step_y[direction_offset] * 3 << 16) >> 2);
            position->velocity_z.v = WORLD_UNITS(-9);
            body->height_offset.value = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        }

        if (((sprite->frame_index == GRIFFON_HIT_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }

        if (((sprite->frame_index == GRIFFON_RETURN_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            position->velocity_x.v = ((tile_center(sprite->tile_x) << 16) - position->x.v) / body->action_timer;
            position->velocity_y.v = ((tile_center(sprite->tile_y) << 16) - position->y.v) / body->action_timer;
        }

        if ((body->action_timer > 0) &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_griffon_turn;
        g_dungeon_status.active_actor = NULL;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        actor_update_node_cursor = NODE_HEADER(actor);

        return;
    }
}

enum {
    GRIFFON_SPELL_RELEASE_FRAME = 5,
    GRIFFON_SPELL_HOLD_TICKS = 16
};

/* Finish the wind-up before waiting for the CD queue. */
void update_griffon_spell_cast(ActorRecord *body, ObjectPosition *position,
                               SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_WIND_UP_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            cast_with_rows_and_advance(body, position, sprite, actor, ability, combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_griffon_turn);
        return;
    }

    case ACTOR_WIND_UP_SPELL_WIND_UP:
        if (!spell_pose_ended(sprite)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_spell_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_WIND_UP_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_WIND_UP_SPELL_FINISH:
        advance_spell_pose(body, sprite, GRIFFON_SPELL_RELEASE_FRAME, GRIFFON_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, griffon_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, update_griffon_turn);
        return;
    }
}

/* Griffon takes a hit: applies the HP change, knocks it back and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_griffon_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 move_timer;
    ObjectNodeHeader *owner_node;

    switch (body->action_phase) {
    case ACTOR_RECOIL_LONG_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 15;
        position->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 15;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, griffon_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_LONG_SETTLE;
            return;
        }

        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            move_timer = ACTOR_RECOIL_FALLBACK_TICKS;
        } else {
            move_timer = RECOIL_WAIT_FOR_ANIMATION;
        }
        body->action_timer = move_timer;

        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_LONG_SLIDE:
        position->velocity_x.v +=
            dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 14;
        position->velocity_y.v +=
            dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 14;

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
            begin_actor_defeat_with_frames(body, position, sprite, griffon_defeat_direction_frames);
            return;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_hurt_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_RECOIL_LONG_SLIDE_AGAIN:
        position->velocity_x.v +=
            dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 14;
        position->velocity_y.v +=
            dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 14;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, griffon_hurt_direction_frames, actor->creature.facing);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_LONG_SETTLE:
        move_timer = body->action_timer;
        if (move_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - current_x) << 15) / move_timer;
            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((target_y - current_y) << 15) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        position->x.v = tile_center(sprite->tile_x) << 16;
        position->y.v = tile_center(sprite->tile_y) << 16;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_griffon_turn;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    update_actor_defeat_removal(body, position, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_griffon_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_griffon_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs update_griffon_turn when it returns
 * nonzero.
 */
void update_griffon_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = update_griffon_turn;
    }
}

/* Keeps the monster asleep, passing its turns with a 1 in 8 chance to wake near the player, then plays its wake-up
 * frames and resumes its actions. */
void update_sleeping_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status;
    s32 actor_flags;
    DungeonGlobalStatus *dungeon_on_sleep;
    DungeonGlobalStatus *dungeon_on_wake;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_sleep_direction_frames, actor->creature.facing);
        dungeon_on_sleep = &g_dungeon_status;
        dungeon_on_sleep->activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *facing_frames;
            void *anim_table;
            anim_table = sprite->frameTable;
            if (anim_table == griffon_alt_direction_frames) {
                sprite->frameTable = griffon_reset_direction_frames;
            } else if (anim_table == griffon_reset_direction_frames) {
                sprite->frameTable = griffon_sleep_direction_frames;
            }
            facing_frames = sprite->frameTable;
            select_sprite_entry(
                sprite, facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                0);
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, actor->creature.facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = update_griffon_turn;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            dungeon_status = &g_dungeon_status;
            if (!(dungeon_status->flags & TURN_ACTORS_MOVE) &&
                ((actor->creature.hp_delta == 0) ||
                 (apply_healing_or_begin_recoil(body, position, sprite, NULL) == 0))) {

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
                    update_carried_griffon(body, position, sprite, actor);
                    return;
                }
                if (actor->creature.pending_turn_updates == 0) {
                    return;
                }
                if (has_pending_actor_or_turn_action(actor) != 0) {
                    if (move_actor_after_in_turn_order(
                            actor,
                            NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }

                update_actor_status_and_mp(actor);
                on_actor_status_updated(actor);
                if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                    SpriteFrameState *reference_tile;
                    s32 room_id;
                    reference_tile = &reference_tile_object;
                    room_id = sprite->room_index;
                    if (((room_id == reference_tile->room_index) &&
                         (room_id >= 0)) ||
                        (get_tile_chebyshev_distance(reference_tile, sprite) < WAKE_RANGE_TILES)) {
                        if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                            end_actor_status_effects(actor, STATUS_SLEEP);
                        }
                    }
                }
                if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                    return;
                }

                SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, actor->creature.facing);
                if (sprite->flags & SPRITE_OFFSCREEN) {
                    actor->creature.state_flags &= ~ACTOR_ASLEEP;
                    body->action_callback.handler = update_griffon_turn;
                    return;
                }
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                body->action_phase++;
                return;
            }
        }
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        dungeon_on_wake = &g_dungeon_status;
        dungeon_on_wake->activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, actor->creature.facing);
        body->action_callback.handler = update_griffon_turn;
        return;

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_griffon_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = griffon_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT: {
        u32 entity_flags;

        if (actor->creature.mp != 0) {

            SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, actor->creature.facing);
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
            update_carried_griffon(body, position, sprite, actor);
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

        SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
    } break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
            body->action_callback.handler = update_griffon_turn;
        }

        return;
    }
}

/* Follows the carrier while the actor is lifted, swapping its sleep frames back if it is awake and has MP. Once set
 * down, resumes its behavior if the floor trap check is positive. */
void update_carried_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_griffon_turn;
    } else if (sprite->frameTable == griffon_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, griffon_move_direction_frames, actor->creature.facing);
    }
}

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_griffon_turn;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_griffon_turn when it
 * returns nonzero.
 */
void settle_griffon_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = update_griffon_turn;
    }
}

/*
 * Runs update_actor_random_warp and installs update_griffon_turn when it returns
 * nonzero.
 */
void update_griffon_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = update_griffon_turn;
    }
}

/* Runs update_actor_fade_in and installs update_griffon_turn when it returns nonzero. */
void update_griffon_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite)) {
        body->action_callback.handler = update_griffon_turn;
    }
}

/* Draws the visible sprites of the linked chain, all with the same vertical vertex offset. */
s32 project_griffon_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position,
                                 SpriteFrameState *sprite) {
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = griffon_sprite_vertex_y_offset[0];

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

/* Spins the sprite and enlarges it, and marks it for removal once it reaches twice its normal size. */

void spin_and_grow_sprite(u16 *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 scale;

    sprite->angle_z += 0x320;
    scale = sprite->scale_y + 0x200;
    sprite->scale_x = sprite->scale_y = scale;
    if (scale >= (ONE * 2)) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Offset of the copied sprite commands in the Griffon effect body. */
#define GRIFFON_TINT_PART_OFFSET 0x28 /* Copy the commands here and point the sprite source at that copy */

/* Creates a tinted sprite above the source with a random rotation; it then spins and grows. */
void create_tinted_rotated_sprite(PositionedSpriteEffectBody *unused_0, ObjectPosition *source_pos,
                                  SpriteFrameState *unused_sprite, s8 green, u8 red_blue) {
    ObjectNodeHeader *node;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    u8 *node_params;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = spin_and_grow_sprite;
        register_node(node, project_sprite_chain);

        sprite = node->sprite;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = node->position;
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        position->z.w.i = source_pos->z.w.i - 40;

        sprite = node->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        sprite->depth_bias = 6;
        node_params = NODE_BODY(node);
        node_params[0] = 0x70;
        node_params[1] = 0x10;
        node_params[2] = 0x10;
        sprite->color.c.g = green;
        sprite->color.c.r = red_blue;
        sprite->color.c.b = red_blue;
        sprite->angle_z = rand() & ANGLE_MASK;

        memcpy(NODE_BODY(node) + GRIFFON_TINT_PART_OFFSET, griffon_tinted_sprite_commands, SPRITE_PART_COMMAND_BYTES);
        sprite->source = NODE_BODY(node) + GRIFFON_TINT_PART_OFFSET;
    }
}

/* Channel levels used by the Griffon tinted sprite emitter. */
enum GriffonTint {
    GRIFFON_TINT_INITIAL_RED_BLUE = 16, /* Start red and blue at this level before increasing both by six a tick */
    GRIFFON_TINT_GREEN = 0x70, /* Keep green fixed as red and blue brighten */
};

/*
 * Emits one tinted sprite each tick. Its red and blue are 16 until 15 ticks are left, then rise by six a tick.
 * Removes the emitter when its ticks run out.
 */
void emit_tinted_sprites_and_expire(PositionedSpriteEffectBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    s32 ticks_left = effect->ticks_remaining;

    if (ticks_left >= 16) {
        create_tinted_rotated_sprite(effect, position, sprite, GRIFFON_TINT_GREEN, GRIFFON_TINT_INITIAL_RED_BLUE);
    } else {
        create_tinted_rotated_sprite(effect, position, sprite, GRIFFON_TINT_GREEN,
                                     ((15 - ticks_left) * 6 + GRIFFON_TINT_INITIAL_RED_BLUE) & 0xFF);
    }

    effect->ticks_remaining--;
    if (effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a hidden emitter at the given position that makes tinted sprites above it for 45 ticks. */
void create_tinted_sprite_emitter(ActorRecord *unused_actor, ObjectPosition *source_pos,
                                  SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *effect_node;
    void *node_storage;
    PositionedSpriteEffectBody *effect;
    SpriteFrameState *sprite;
    ObjectPosition *effect_pos;

    effect_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect_node != NULL) {
        node_storage = effect_node;
        effect = node_storage + NODE_HEADER_BYTES;
        effect->ticks_remaining = 45;
        effect_node->update_callback = emit_tinted_sprites_and_expire;
        register_node(effect_node, project_sprite_chain);
        effect_pos = effect_node->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i;
        sprite = effect_node->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = 0;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->flags |= SPRITE_HIDDEN;
    }
}

/* Puts the monster into the replacement state with no turns left; once the choosing is over and no dungeon activity
 * is pending, clears its handler and counts a pending action. */
void wait_to_begin_griffon_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                       SpriteFrameState *unused_sprite, ActorRecord *actor) {
    s32 replacement_action = MONSTER_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    body->action_callback.handler = wait_to_begin_griffon_replacement;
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
void finish_griffon_effect_and_tint(MonsterTintTransition *task, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;

    if (task->phase == MONSTER_TINT_PLAY_OVERLAY) {
        griffon_transition_sprite_source[0] = sprite->source;
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(task));
            task->ticks = 16;
            task->phase++;
            return;
        }
    } else {
        game_work->view.tint.parts.r +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.r) / task->ticks;
        game_work->view.tint.parts.g +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.g) / task->ticks;
        game_work->view.tint.parts.b +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.b) / task->ticks;

        task->ticks--;
        if (task->ticks <= 0) {
            NODE_MARK_REMOVE(task);
        }
    }
}

/* Loads transition effects, fades the view tint, replaces the actor, and restores the new actor's facing. */
void update_griffon_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 cue_seek_done;
    CVECTOR *target_color;
    GameWork *game_work = &g_game_work;
    SpriteFrameState *model_sprite;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    ActorRecord *new_actor;

    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(&griffon_image_commands, griffon_image_load_done, IMAGE_QUEUE_READ);
        body->tail.scratch.griffon.unk_B0 = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (griffon_image_load_done[0] == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(&griffon_image_commands, griffon_image_load_done, IMAGE_EXECUTE_STREAM);
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        griffon_cue_seek_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, griffon_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 16;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            cue_seek_done = griffon_cue_seek_done[0];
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
        ObjectPosition *effect_position;
        s32 position_z;

        node = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = finish_griffon_effect_and_tint;
        register_node(node, project_griffon_sprite_chain);
        body->tail.scratch.griffon.effect = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        effect_position = node->position;
        position_z = position->z.v;
        griffon_sprite_vertex_y_offset[0] = 5;
        effect_position->z.v = position_z;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % REPLACEMENT_EFFECT_COUNT;
        }
        select_record_entry_and_value(
            effect_sprite, dungeon_resource_buffer.image_pack + griffon_cd_effect_resource_offsets[effect_index], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        create_tinted_sprite_emitter(body, position, sprite);
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = body->tail.scratch.griffon.effect;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_timer = 16;
            body->action_phase++;
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
            unlink_entity_node(actor);
            node = NODE_HEADER(actor);
            *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, griffon_transition_sprite_source[0],
                                               griffon_sprite_vertex_y_offset[0],
                                               &monster_replacement_complete) == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        /* Active node dispatch tests the sign bit of this callback word. */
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
        model_sprite = NODE_HEADER(new_actor)->sprite;
        direction = VIEW_DIRECTION(new_actor->creature.facing);
        direction_frames = model_sprite->frameTable;
        set_sprite_group_frame(model_sprite, direction_frames[direction], model_sprite->frame_index);
        model_sprite->flags &= ~SPRITE_FLIP_X;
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
 * Runs resolve_actor_floor_trap_once and installs update_griffon_turn when it returns
 * positive.
 */
void update_griffon_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_griffon_turn;
    }
}

/* Returns the monster to its normal behavior once it has landed, hovering again if it can.
 */
void finish_griffon_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor) > 0) {
        body->action_callback.handler = update_griffon_turn;
    }
}
