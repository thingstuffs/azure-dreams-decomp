#include "shared/direction.h"
#include "engine/graphics/sprite_animation.h"
#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Grineut actor spawning, movement, attacks, and sprite effects. */
#include "dungeon/monster/grineut.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "engine/cd.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/animation.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/spell_turn.h"
#include "shared/spell_ids.h"

ActorRecord *(*const grineut_spawn_entry)(s16 kind_flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_grineut;
void (*const grineut_update_entry)(ActorRecord *entity, ObjectPosition *motion,
                                   SpriteFrameState *part) = update_grineut_motion_and_facing;

/* Creates Grineut at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_grineut(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;

    actor = NULL;
    node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_grineut_motion_and_facing;
        actor->creature.species = MONSTER_GRINEUT;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = grineut_direction_frames;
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
                    sprite->frameTable = grineut_sleep_direction_frames;
                }
            }
        }

        init_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = update_grineut_turn;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_grineut_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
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

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = entity->action_callback.handler;
        if (callback == update_grineut_turn) {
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
    grineut_callbacks[entity->action_id](entity, position, sprite, entity);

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

/* Selects movement, attacks, and spells from actor status and creates sprite effects during idle
 * animation. */
void update_grineut_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectNodeHeader *created;
    ActorRecord *child;
    SpriteFrameState *child_sprite;
    ObjectNodeHeader *effect_node;
    s32 color;
    SpriteSourceEntry *frame_entry;
    void *sprite_source;
    u16 facing_flags;
    SVECTOR offset;
    s8 room_id;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        begin_monster_path_step_or_hop(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == grineut_sleep_direction_frames) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == grineut_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = NULL;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, grineut_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            select_view_frames_if_changed(sprite, actor, grineut_direction_frames);
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, grineut_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_grineut(body, position, sprite, actor);
            SELECT_VIEW_FRAMES(sprite, grineut_alt_direction_frames, actor->creature.facing);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }

    room_id = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y) {
            choose_grineut_move(body, position, sprite, actor);
            return;
        }
        if (!action_pending(actor)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_grineut_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!action_pending(actor)) {
                choose_grineut_move(body, position, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_grineut_attack(body, position, sprite, actor) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_grineut_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3: {
            ActorRecord *player;
            s16 facing;

            facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                          reference_tile_object.tile_y, &facing_flags);
            player = primary_actor_record;
            actor->creature.facing = facing;
            if (player->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, grineut_alt_direction_frames,
                                         update_grineut_turn);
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
            begin_actor_spell_action(body, position, sprite, grineut_alt_direction_frames, update_grineut_turn);
            return;

        case TURN_ACTION_MOVE:
        default:
            choose_grineut_move(body, position, sprite, actor);
            return;
        }
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        if (room_id < 0 || !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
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

    if ((sprite->frameTable != grineut_direction_frames) &&
        (sprite->frameTable != grineut_alt_direction_frames)) {
        SELECT_VIEW_FRAMES(sprite, grineut_direction_frames, actor->creature.facing);
        body->tail.scratch.grineut.animation_timer = 1;
    } else if (sprite->flags & SPRITE_ANIM_DONE) {
        s16 timer = body->tail.scratch.grineut.animation_timer - 1;
        u8 *facing_frames;

        body->tail.scratch.grineut.animation_timer = timer;
        if (timer < 0) {
            body->tail.scratch.grineut.animation_timer = (rand() & 0x1F) + 0x20;
        }
        if (body->tail.scratch.grineut.animation_timer < 2) {
            sprite->frameTable = grineut_direction_frames;
        } else {
            sprite->frameTable = grineut_alt_direction_frames;
        }
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite,
                            facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                            0);
    }

    if (!get_sprite_attachment_offset(sprite->source, sprite, &offset, 1)) {
        return;
    }
    if (sprite->frameTable != grineut_direction_frames) {
        return;
    }

    created = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    /* The null check reuses the sprite register. */
    sprite = body->action_work.effect_node = created;
    effect_node = created;
    if (sprite == NULL) {
        return;
    }
    register_node(effect_node, project_sprite_chain);
    color = COLOR_NEUTRAL;
    effect_node->update_callback = update_sprite_removing_when_flagged;
    effect_node->position->x.w.i =
        position->x.w.i + offset.vx;
    effect_node->position->y.w.i =
        position->y.w.i + offset.vy;
    effect_node->position->z.w.i =
        position->z.w.i + offset.vz;
    child_sprite = effect_node->sprite;
    frame_entry = &secondary_sprite;
    child = NODE_BODY(effect_node);
    child->action_phase = 0;
    child_sprite->scale_x = child_sprite->scale_y = ONE * 3 / 4;
    child_sprite->color.word = color;
    child_sprite->frame_entry = frame_entry;
    child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    sprite_source = frame_entry->source;
    child_sprite->frame_index = 0;
    child_sprite->frame_ticks = 0;
    child_sprite->source = sprite_source;
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void begin_monster_path_step_or_hop(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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

    select_view_frames_if_changed(sprite, actor, grineut_move_direction_frames);

    x = sprite->tile_x;
    y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, tile_mask);

    direction = get_rounded_facing_and_rounding_flag(x, y, actor->creature.path_x[actor->creature.action_param],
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
        begin_grineut_tile_hop(body, position, sprite, actor);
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

void choose_grineut_move(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_grineut_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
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

/* Starts the directional movement animation and shifts the position opposite the actor's facing. */
void begin_grineut_tile_hop(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction;
    s16 *direction_x;

    direction = FACING_DIRECTION(actor->creature.facing);
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    SELECT_VIEW_FRAMES(sprite, grineut_hop_start_direction_frames, actor->creature.facing);
    direction_x = dir_step_x;
    position->x.v -= direction_x[direction] << 19;
    position->y.v -= dir_step_y[direction] << 19;
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        SELECT_VIEW_FRAMES(sprite, grineut_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}

/* Once it can claim the action slot, puts the monster into the attack state, facing its way, and prepares the
 * strike, spending one turn update. */
void begin_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, grineut_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_grineut_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_grineut_move(entity, position, sprite, entity);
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
        choose_grineut_move(entity, position, sprite, entity);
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
 * Moves Grineut to its tile; on arrival spends MP, advances status timers and, unless a floor trap goes off, resumes
 * its behavior. Fast turns keep it on the ground.
 */
void walk_grineut_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = &update_grineut_turn;
        body->height_offset.value = 0;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = 0;
    }
}

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void update_grineut_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
        SELECT_VIEW_FRAMES(sprite, grineut_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->tail.scratch.grineut.timer = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->tail.scratch.grineut.timer;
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
                body->tail.scratch.grineut.timer;

            body->action_data.height =
                (-rsin(body->tail.scratch.grineut.timer * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }

        height_offset = body->height_offset.value;
        arc_offset = body->action_data.height;
        height_offset += arc_offset;
        next_move_ticks = --body->tail.scratch.grineut.timer;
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
            SELECT_VIEW_FRAMES(sprite, grineut_landing_direction_frames, actor->creature.facing);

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
        body->action_callback.handler = update_grineut_turn;
        on_actor_status_updated(actor);
    }
}

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_grineut_turn;
    }
}

/* Frame cues for the airborne attack of Grineut. */
enum GrineutAttackFrame {
    GRINEUT_HIT_FRAME = 3, /* Apply damage when the attack animation reaches the hit frame */
    GRINEUT_RETURN_FRAME = 5, /* Set horizontal velocity to reach the center of the starting tile */
};

/* Animates a backward step and forward attack, applies damage, then recenters the actor and spends MP. */
void update_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_y;
    s32 direction;
    s32 wrap_base;
    s32 x_velocity;
    s32 y_velocity;
    s32 z_velocity;
    s32 speed_component;
    s32 facing;

    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        facing = FACING_DIRECTION(actor->creature.facing);
        direction = facing + DIRECTION_HALF_TURN;
        wrap_base = direction;
        if (direction < 0) {
            wrap_base = facing + 11;
        }
        direction -= wrap_base & 0x18;
        position->velocity_x.v =
            dir_step_x[direction] * WORLD_UNITS(6);
        direction_y = dir_step_y[direction];
        position->velocity_z.v = 0;
        position->velocity_y.v = direction_y * WORLD_UNITS(6);
        sprite->frameTable = grineut_alt_direction_frames;
        select_sprite_entry(sprite,
                            (*(grineut_alt_direction_frames + VIEW_DIRECTION(actor->creature.facing))),
                            0);
        body->action_timer = 0;
        body->action_phase += 1;
        return;

    case ACTOR_STAGED_ATTACK_START:
        x_velocity = position->velocity_x.v;
        y_velocity = position->velocity_y.v;
        position->velocity_x.v = x_velocity - (x_velocity >> 2);
        position->velocity_y.v = y_velocity - (y_velocity >> 2);
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = grineut_attack_direction_frames;
            select_sprite_entry(sprite,
                                (*(grineut_attack_direction_frames + VIEW_DIRECTION(actor->creature.facing))),
                                0);
            body->action_timer = 20;
            body->action_phase += 1;
            return;
        }
        return;

    case ACTOR_STAGED_ATTACK_STRIKE:
        z_velocity = position->velocity_z.v;
        body->action_timer--;
        if (body->action_timer < 12) {
            z_velocity += 0x1400;
        } else {
            z_velocity += WORLD_UNITS(2);
        }
        position->velocity_z.v = z_velocity;
        body->height_offset.value += z_velocity;

        if (body->action_timer == 17) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
            direction = FACING_DIRECTION(actor->creature.facing);
            speed_component = dir_step_x[direction] * WORLD_UNITS(3);
            position->velocity_x.v = speed_component + (speed_component >> 2);
            speed_component = dir_step_y[direction] * WORLD_UNITS(3);
            position->velocity_y.v = speed_component + (speed_component >> 2);
        }

        if (((sprite->frame_index == GRINEUT_HIT_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }

        if (((sprite->frame_index == GRINEUT_RETURN_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            position->velocity_x.v = ((tile_center(sprite->tile_x) << 16) - position->x.v) / body->action_timer;
            position->velocity_y.v = ((tile_center(sprite->tile_y) << 16) - position->y.v) / body->action_timer;
        }

        if ((body->action_timer <= 0) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_phase += 1;
            return;
        }
        return;

    case ACTOR_STAGED_ATTACK_FINISH:
        if ((body->action_timer <= 0) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_grineut_turn;
            g_dungeon_status.active_actor = NULL;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates == 0) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            actor_update_node_cursor = NODE_HEADER(actor);
        }
    }
}

enum {
    GRINEUT_SPELL_RELEASE_FRAME = 12,
    GRINEUT_SPELL_HOLD_TICKS = 16,
    GRINEUT_SPELL_SOUND_TICKS = 16,
    GRINEUT_SPELL_SECOND_SOUND = 0x610
};

/* The second pose times its own sound separately from the release hold. */
void update_grineut_spell_cast(ActorRecord *body, ObjectPosition *position,
                               SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_LATE_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            cast_with_rows_and_advance(body, position, sprite, actor, ability, combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_grineut_turn);
        return;
    }

    case ACTOR_LATE_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_LATE_SPELL_WAIT_FRAMES:
        if (!spell_pose_ended(sprite)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, grineut_spell_direction_frames, actor->creature.facing);
        body->tail.scratch.grineut.timer = GRINEUT_SPELL_SOUND_TICKS;
        body->action_phase++;
        return;

    case ACTOR_LATE_SPELL_FINISH:
        if (--body->tail.scratch.grineut.timer == 0) {
            play_sound_if_enabled(GRINEUT_SPELL_SECOND_SOUND);
        }
        advance_spell_pose(body, sprite, GRINEUT_SPELL_RELEASE_FRAME, GRINEUT_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, grineut_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, update_grineut_turn);
        return;
    }
}

/* Grineut takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_grineut_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction;
    s16 timer;
    ObjectNodeHeader *owner_node;

    direction = FACING_DIRECTION(actor->creature.movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_LONG_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v = dir_step_x[direction] << 18;
        position->velocity_y.v = dir_step_y[direction] << 18;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, grineut_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_LONG_SETTLE;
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

    /* fallthrough */
    case ACTOR_RECOIL_LONG_SLIDE:
        position->velocity_x.v -= dir_step_x[direction] << 14;
        position->velocity_y.v -= dir_step_y[direction] << 14;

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
            begin_actor_defeat_with_frames(body, position, sprite, grineut_defeat_direction_frames);
            return;
        }
        SELECT_VIEW_FRAMES(sprite, grineut_hurt_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_RECOIL_LONG_SLIDE_AGAIN:
        position->velocity_x.v -= dir_step_x[direction] << 14;
        position->velocity_y.v -= dir_step_y[direction] << 14;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, grineut_hurt_direction_frames, actor->creature.facing);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_LONG_SETTLE:
        timer = body->action_timer;
        if (timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - current_x) << 15) / timer;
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
        body->action_callback.handler = update_grineut_turn;

        return;

    default:
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    update_actor_defeat_removal(body, position, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_grineut_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_grineut_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs update_grineut_turn when it returns
 * nonzero.
 */
void update_grineut_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = update_grineut_turn;
    }
}

/* Keeps the monster asleep, passing its turns with a 1 in 8 chance to wake near the player, then plays its wake-up
 * frames and resumes its actions. */
void update_sleeping_monster_and_get_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
        SELECT_VIEW_FRAMES(sprite, grineut_sleep_direction_frames, actor->creature.facing);
        dungeon_on_sleep = &g_dungeon_status;
        dungeon_on_sleep->activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *facing_frames;
            void *anim_table;
            anim_table = sprite->frameTable;
            if (anim_table == grineut_alt_direction_frames) {
                sprite->frameTable = grineut_reset_direction_frames;
            } else if (anim_table == grineut_reset_direction_frames) {
                sprite->frameTable = grineut_sleep_direction_frames;
            }
            facing_frames = sprite->frameTable;
            select_sprite_entry(
                sprite, facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                0);
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = update_grineut_turn;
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
                    update_carried_grineut(body, position, sprite, actor);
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

                SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
                if (sprite->flags & SPRITE_OFFSCREEN) {
                    actor->creature.state_flags &= ~ACTOR_ASLEEP;
                    body->action_callback.handler = update_grineut_turn;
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
        SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
        body->action_callback.handler = update_grineut_turn;
        return;

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_grineut_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = grineut_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT: {
        u32 entity_flags;

        if (actor->creature.mp != 0) {

            SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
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
            update_carried_grineut(body, position, sprite, actor);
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

        SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
    } break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
            body->action_callback.handler = update_grineut_turn;
        }

        return;
    }
}

/* Follows the carrier while the actor is lifted, swapping its sleep frames back if it is awake and has MP. Once set
 * down, resumes Grineut actions if the floor trap check is positive. */
void update_carried_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_grineut_turn;
    } else if (sprite->frameTable == grineut_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, grineut_move_direction_frames, actor->creature.facing);
    }
}

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_grineut_turn;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_grineut_turn when it
 * returns nonzero.
 */
void settle_grineut_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = update_grineut_turn;
    }
}

/*
 * Runs update_actor_random_warp and installs update_grineut_turn when it returns
 * nonzero.
 */
void update_grineut_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = update_grineut_turn;
    }
}

/* Runs update_actor_fade_in and installs update_grineut_turn when it returns nonzero. */
void update_grineut_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite)) {
        body->action_callback.handler = update_grineut_turn;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs update_grineut_turn when it
 * returns positive.
 */
void update_grineut_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_grineut_turn;
    }
}

/* Returns the monster to its normal behavior once it has landed, hovering again if it can.
 */
void finish_grineut_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor) > 0) {
        body->action_callback.handler = update_grineut_turn;
    }
}
