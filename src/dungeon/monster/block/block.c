#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "dungeon/player/object/experience.h"
#include "shared/object_node.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/level/room_flags.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Block actor spawning, movement, attacks, and radial visual effects. */
#include "dungeon/monster/block.h"
#include "dungeon/modules.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "engine/cd.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state_ids.h"
#include "slus.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "shared/disc_layout.h"
#include "dungeon/actor/animation.h"
#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/path_choice.h"
#include "shared/spell_ids.h"

/* The first two words of the bank. The loader takes the routine that makes the monster from the first one
 * (load_monster_code_module). The second is the routine that moves and turns it; no reader of that word is known. */
ActorRecord *(*const block_spawn_entry)(s16, s16, s16, s16) = spawn_block;
void (*const block_update_entry)(ActorRecord *, ObjectPosition *, SpriteFrameState *) = update_block_motion_and_facing;

/* Makes the sprite ready to draw at the given position: additive, neutral gray and full size. The body keeps its
 * owner. */
void init_additive_gray_sprite(ObjectNodeHeader *object, ActorRecord *owner, ObjectPosition *source_coords) {
    SpriteFrameState *part;
    ObjectPosition *copy;
    ExpandShrinkEffectBody *body;

    body = NODE_BODY(object);
    body->actor = owner;
    register_node(object, project_sprite_chain);

    part = object->sprite;
    part->tpage_abr = BLEND_ADD;
    part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

    copy = object->position;
    copy->x.w.i = source_coords->x.w.i;
    copy->y.w.i = source_coords->y.w.i;
    copy->z.w.i = source_coords->z.w.i;

    part = object->sprite;
    part->scale_x = part->scale_y = ONE;
    part->color.c.r = part->color.c.g = part->color.c.b = COLOR_NEUTRAL_LEVEL;
}

/* Expands and brightens the rotating effect, then shrinks and fades it until its timer expires. */
void expand_then_shrink_effect(ExpandShrinkEffectBody *effect,
                               ObjectPosition *unused_position,
                               SpriteFrameState *sprite) {
    s32 fade_brightness;
    u8 brightness;

    switch (effect->phase) {
    case BLOCK_SPELL_GROW_AND_BRIGHTEN:
        sprite->scale_x += 0x258;
        sprite->scale_y += 0x258;
        brightness = sprite->color.c.b + 0xC;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        if (sprite->scale_x < 0x1770) {
            break;
        }
        effect->phase++;
        break;
    case BLOCK_SPELL_FLASH:
        sprite->tpage_abr = BLEND_ADD;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = BLOCK_SPELL_FLASH_LEVEL;
        effect->phase++;
        break;
    case BLOCK_SPELL_SHRINK_AND_FADE:
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        effect->timer--;
        sprite->scale_x -= 0x190;
        sprite->scale_y -= 0x190;
        fade_brightness = (effect->timer << 7) /
                          effect->duration;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_brightness;
        break;
    }

    sprite->angle_z += 0x190;
    if (effect->timer <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a Block actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_block(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_side;
    s32 property_flags;
    s32 state_flags;
    ActorRecord *spawned_actor;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;

    spawned_actor = NULL;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        void *direction_frames;

        spawned_actor = NODE_BODY(object);
        object->update_callback = update_block_motion_and_facing;
        spawned_actor->creature.species = MONSTER_BLOCK;
        register_node(object, project_sprite_chain);

        position = object->position;
        direction_frames = block_direction_frames;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = tile_y;
        /* Keep the actor alias live through sprite initialization. */
        actor = spawned_actor;
        sprite->frameTable = direction_frames;
        sprite->tile_x = tile_x;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = spawned_actor->creature.property_flags;
            state_flags = spawned_actor->creature.state_flags;
            property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            property_flags = spawned_actor->creature.property_flags;
            state_flags = spawned_actor->creature.state_flags;
            property_flags |= ACTOR_BASE_PLAYER_SIDE;
            state_flags |= ACTOR_PLAYER_SIDE;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0 &&
                   (spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP) == 0 &&
                   (generate_random_value() & 1) != 0) {
            set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
            sprite->frameTable = block_sleep_direction_frames;
        }

        init_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_block_turn;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_block_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor = entity;
    s32 direction;
    s16 flip_direction;
    s16 previous_turn_updates;
    ActorActionHandler callback;
    u16 sprite_flags;
    s16 floor_height;
    s16 ground_height;
    s16 direction_index;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = entity->action_callback.handler;
        if (early_callback == update_block_turn) {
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

    callback = entity->action_callback.handler;
    if (callback != NULL) {
        callback(entity, position, sprite, entity);
    }

    block_callbacks[entity->action_id](entity, position, sprite, entity);

    if (previous_turn_updates != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, position, sprite, entity);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(entity->creature.facing);
        direction_index = direction;
        flip_direction = direction;

        if (entity->sprite_direction != direction_index) {
            u8 *direction_frames = sprite->frameTable;
            if (direction_frames != NULL) {
                set_sprite_group_frame(sprite, direction_frames[direction_index], sprite->frame_index);
            }
            entity->sprite_direction = direction;
        }

        if (dir_sprite_flag[flip_direction] != 0) {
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
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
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
        floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                     actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            ground_height = actor->creature.ground_height;
            if (entity->height_offset.parts.high + ground_height < floor_height) {
                actor->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= ground_height) {
                    entity->height_offset.value = 0;
                } else {
                    entity->height_offset.parts.high = floor_height - actor->creature.ground_height;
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

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void update_block_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 facing_flags;
    u8 *frames;
    s8 room;
    s32 actor_flags;
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_actor_stored_path(body, position, sprite, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == block_sleep_direction_frames) return;
        SELECT_VIEW_FRAMES(sprite, block_reset_direction_frames, actor->creature.facing);
        return;
    }
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == block_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = NULL;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, block_reset_direction_frames) != 0) return;
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (body->action_id != ACTOR_STATE_NO_OP) {
            select_view_frames_if_changed(sprite, actor, block_direction_frames);
            body->action_id = ACTOR_STATE_NO_OP;
        }
        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(body, position, sprite, block_hurt_direction_frames) != 0)
            return;
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_block(body, position, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0 && apply_pending_actor_level_up(body, position, sprite, actor) != 0)
            begin_block_replacement(body, position, sprite, actor);
    }
    room = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room;
    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y) {
            choose_monster_move(body, position, sprite, actor);
            return;
        }
        if (!action_pending(actor)) {
            if ((!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) ||
                 move_actor_after_in_turn_order(
                     actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) == 0) &&
                resolve_block_turn_choice(body, position, sprite, 0) != 0) {
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
                if (!action_pending(actor)) {
                    choose_monster_move(body, position, sprite, actor);
                    return;
                }
            } else return;
        }
        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_begin_adjacent_actor_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED)
                begin_unchecked_directional_attack(body, position, sprite, actor);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            actor->creature.facing =
                get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                     reference_tile_object.tile_y, &facing_flags);
            if (primary_actor_record->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, block_spell_direction_frames, update_block_turn);
                return;
            }
         /* Without an attack of the player the combined action waits, as TURN_ACTION_WAIT does. */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, block_spell_direction_frames, update_block_turn);
            return;
        default:
            choose_monster_move(body, position, sprite, actor);
            return;
        }
    }
    actor_flags = actor->creature.state_flags;
    if (!(actor_flags & ACTOR_PLAYER_SIDE) && (room < 0 || !(dungeon_rooms[room].flags & ROOM_HOLY_BEAM)) &&
        !(actor_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
        if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                      reference_tile_object.tile_y) != 0)
            actor->creature.facing =
                get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                     reference_tile_object.tile_y, &facing_flags);
    }
    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) || (sprite->flags & SPRITE_UPDATED_THIS_FRAME)) return;
    frames = block_direction_frames;
    if (sprite->frameTable == frames) return;
    SELECT_VIEW_FRAMES(sprite, frames, actor->creature.facing);
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_actor_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 step_count;
    s32 tile_mask;
    s32 old_x;
    s32 old_y;
    s32 new_x;
    s32 new_y;
    s16 heading;
    s16 move_result;
    s32 result_code;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (!(actor->creature.movement_queue_state > actor->creature.action_param)) {
        return;
    }

    select_view_frames_if_changed(sprite, actor, block_move_direction_frames);

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

    heading = get_rounded_facing_and_rounding_flag(
        old_x,
        old_y,
        actor->creature.path_x[actor->creature.action_param],
        actor->creature.path_y[actor->creature.action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, tile_mask);
    actor->creature.facing = heading;

    result_code = move_result;
    if (result_code == MOVE_DOWN) {
        if (!(g_dungeon_status.flags & TURN_FAST)) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                begin_block_hop_to_tile(body, position, sprite, actor);
                body->action_data.halves.low = move_result;
            } else {
                body->action_id = ACTOR_STATE_WALK;
            }
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
    } else {
        if (result_code == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_block_hop_to_tile(body, position, sprite, actor);
            body->action_data.halves.low = move_result;
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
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

void choose_monster_move(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_begin_adjacent_actor_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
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
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, and selects the camera-relative eight-way sprite entry
 * from block_hop_start_direction_frames.
 */
void begin_block_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    SELECT_VIEW_FRAMES(sprite, block_hop_start_direction_frames, actor->creature.facing);
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_begin_adjacent_actor_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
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
        SELECT_VIEW_FRAMES(sprite, block_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}

/* Claims an action slot, enters the attack state with the normal facing frames, and prepares the target
 * and damage. */
void begin_unchecked_directional_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, block_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_block_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_monster_move(entity, position, sprite, entity);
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
        choose_monster_move(entity, position, sprite, entity);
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

/* When the tile movement finishes, spends MP and advances status timers; unless a floor trap goes off, resumes the turn
 * actions and zeroes the height offset.
 */
void walk_block_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_block_turn;
            body->height_offset.value = 0;
        }
    }
}

/* Interpolates movement and height to the destination tile, emits landing effects, spends MP, and checks
 * traps. */
void update_block_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    u16 facing_flags;
    s32 move_frames;
    s16 height_frame;
    s32 actor_flags;
    s32 scaled_height_delta;
    s32 velocity_x;
    s32 velocity_y;
    s32 coord_or_frames;
    u16 action_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, block_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
        body->action_data.halves.high = sample_terrain_surface_height(
            tile_center(sprite->tile_x), tile_center(sprite->tile_y), actor->creature.ground_height - HEIGHT_STEP);
        body->tail.scratch.block.saved_height = position->z.w.i;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        move_frames = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (move_frames != 0) {
            velocity_x = sprite->tile_x;
            coord_or_frames = position->x.w.i;
            velocity_x <<= TILE_SHIFT;
            coord_or_frames -= TILE_SIZE / 2;
            velocity_x = ((velocity_x - coord_or_frames) << 16) / move_frames;
            coord_or_frames = position->y.w.i;
            position->velocity_x.v = velocity_x;
            velocity_y = sprite->tile_y;
            coord_or_frames -= TILE_SIZE / 2;
            velocity_y <<= TILE_SHIFT;
            velocity_y -= coord_or_frames;
            coord_or_frames = body->action_count;
            velocity_y = (velocity_y << 16) / coord_or_frames;
            position->velocity_y.v = velocity_y;
            if (body->action_data.halves.low == MOVE_UP) {
                body->action_work.height = (0 - rsin(body->action_count * 0x155)) << 9;
                body->height_offset.value += body->action_work.height;
            } else {
                position->velocity_z.v = 0;
                height_frame = body->action_count;
                switch (height_frame) {
                case 6:
                    body->height_offset.value =
                        -0x20000 - ((body->action_data.halves.high - body->tail.scratch.block.saved_height) << 16);
                    actor->creature.state_flags &= ~ACTOR_GROUNDED;
                    break;
                case HOP_FRAMES:
                    body->height_offset.value =
                        0 - ((body->action_data.halves.high - body->tail.scratch.block.saved_height) << 16);
                    actor->creature.state_flags &= ~ACTOR_GROUNDED;
                    break;
                case 4:
                    scaled_height_delta = (body->action_data.halves.high - body->tail.scratch.block.saved_height) * 3;
                    body->height_offset.value = 0 - ((scaled_height_delta / 4) << 16);
                    actor->creature.state_flags &= ~ACTOR_GROUNDED;
                    break;
                case 3:
                    body->height_offset.value =
                        0 - ((((body->action_data.halves.high - body->tail.scratch.block.saved_height) * 2) / 5) << 16);
                    break;
                default:
                    body->height_offset.value = 0;
                    break;
                }
            }
        }
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.value = 0;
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
            SELECT_VIEW_FRAMES(sprite, block_landing_direction_frames, actor->creature.facing);
            start_camera_shake(4, 8);
            spawn_ground_burst_for_tile(position);
            body->action_phase = ACTOR_HOP_RECOVER;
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
            action_flags = actor->creature.action_flags;
            if (action_flags & ACTOR_ACTION_PENDING) {
                actor->creature.action_flags = action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                         reference_tile_object.tile_y, &facing_flags);
            }
        }
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_block_turn;
            on_actor_status_updated(actor);
        }
    }
}

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_block_turn;
    }
}

/* Time Block's strike sound and damage with the attack animation, resolving the hit immediately off screen. Apply
 * the attack's MP cost and resume turn handling when the animation ends or Block is off screen. */
void update_block_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
                        /* fall through */
    case ACTOR_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, block_attack_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer == 7 || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }
        if (body->action_timer == 6) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }
        if (body->action_timer == 8) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 15 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->action_phase++;
        }
        return;
    case ACTOR_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_block_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}

enum {
    BLOCK_SPELL_RELEASE_FRAME = 5,
    BLOCK_SPELL_SHRINK_TICKS = 10,
    BLOCK_SPELL_COPY_HEIGHT = 30,
    BLOCK_SPELL_RELEASE_TIMER = 32
};

/* Block starts its expanding sprite only after the CD queue drains. */
void update_block_spell_cast(ActorRecord *body, ObjectPosition *position,
                             SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            body->action_phase++;
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_block_turn);
        return;
    }

    case ACTOR_HELD_SPELL_WAIT_CD: {
        ObjectNodeHeader *cast_flash_node;

        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        cast_flash_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (cast_flash_node != NULL) {
            ExpandShrinkEffectBody *effect_body;
            ObjectPosition *effect_position;
            SpriteFrameState *effect_sprite;

            init_additive_gray_sprite(cast_flash_node, body, position);
            effect_body = NODE_BODY(cast_flash_node);
            effect_body->timer = BLOCK_SPELL_SHRINK_TICKS;
            effect_body->duration = BLOCK_SPELL_SHRINK_TICKS;
            effect_position = cast_flash_node->position;
            cast_flash_node->update_callback = expand_then_shrink_effect;
            effect_position->z.w.i -= BLOCK_SPELL_COPY_HEIGHT;

            /* Start dark and at zero size. The callback grows and brightens the copy. */
            effect_sprite = cast_flash_node->sprite;
            effect_sprite->tpage_abr = BLEND_ADD_QUARTER;
            effect_sprite->depth_bias = 6;
            effect_sprite->scale_y = 0;
            effect_sprite->scale_x = 0;
            effect_sprite->color.c.b = 0;
            effect_sprite->color.c.g = 0;
            effect_sprite->color.c.r = 0;
            effect_body->sprite_source = block_spell_effect_sprite_source_template;
            effect_sprite->source = &effect_body->sprite_source;
        }
        play_sound_if_enabled(AUDIO_SPELL_CAST);
        return;
    }

    case ACTOR_HELD_SPELL_RELEASE:
        if ((sprite->frame_index == BLOCK_SPELL_RELEASE_FRAME && spell_frame_stepped(sprite)) ||
            spell_pose_ended(sprite)) {
            body->action_timer = BLOCK_SPELL_RELEASE_TIMER;
            release_spell_and_advance(body);
        }
        return;

    case ACTOR_HELD_SPELL_FINISH:
        clear_finished_spell_timer(body);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, block_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_always_spending(body, actor, update_block_turn);
        return;
    }
}

/* Applies Block's HP change and plays its recoil in place with ground bursts and a camera shake; at zero HP starts
 * the defeat, else recenters it and resumes its turns. */
void update_block_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 wait_ticks;
    ActorActionHandler next_handler;

    switch (body->action_phase) {
    case ACTOR_RECOIL_IN_PLACE_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v = position->velocity_y.v = 0;
        spawn_ground_burst_for_tile(position);
        spawn_ground_burst_for_tile(position);
        spawn_ground_burst_for_tile(position);
        spawn_ground_burst_for_tile(position);
        start_camera_shake(4, 6);
        body->action_phase++;
        if (actor->creature.hp != 0) {
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_timer = 0;
                body->action_phase = ACTOR_RECOIL_IN_PLACE_SETTLE;
                return;
            }
            wait_ticks = RECOIL_WAIT_FOR_ANIMATION;
            if (actor->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY))
                wait_ticks = ACTOR_RECOIL_FALLBACK_TICKS;
            body->action_timer = wait_ticks;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, block_defeat_direction_frames);
            return;
        }
    /* fallthrough */
    case ACTOR_RECOIL_IN_PLACE_WAIT:
        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else {
            if (sprite->flags & SPRITE_ANIM_DONE)
                body->action_timer = RECOIL_WAIT_DONE;
        }
        if (body->action_timer != RECOIL_WAIT_DONE)
            return;
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, block_defeat_direction_frames);
            return;
        }
        start_camera_shake(1, 1);
        body->action_timer = 8;
        body->action_phase++;
        return;
    case ACTOR_RECOIL_IN_PLACE_SETTLE:
        body->action_timer--;
        if (body->action_timer > 0)
            return;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        next_handler = update_block_turn;
        body->action_callback.handler = next_handler;
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_defeat_removal(body, position, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_block_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_block_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs update_block_turn when it returns
 * nonzero.
 */
void update_block_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_block_turn;
    }
}

/* Keeps the monster asleep, passing its turns with a 1 in 8 chance to wake near the player, then plays its wake-up
 * frames and resumes its actions. */
void update_sleeping_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *status;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, block_sleep_direction_frames, actor->creature.facing);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            status = &g_dungeon_status;
            if (status->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                    return;
                }
            }
            if (actor->creature.mp == 0) {
                if (status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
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
                update_carried_block(body, position, sprite, actor);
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

            SELECT_VIEW_FRAMES(sprite, block_status_frames, actor->creature.facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_callback.handler = update_block_turn;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;

            body->action_phase++;
            return;
        }
        SELECT_VIEW_FRAMES(sprite, block_status_frames, actor->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_callback.handler = update_block_turn;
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

        body->action_callback.handler = update_block_turn;

        return;
    }
}

/* Handles HP changes and status updates while Block waits for MP. Once MP returns, switches to the status frames and
 * resumes turn processing when the animation ends or Block is offscreen. */
void wait_block_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 entity_flags;
    s32 direction;
    DungeonGlobalStatus *dungeon_status;
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = block_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, block_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            DungeonGlobalStatus *activity_status;

            sprite->frameTable = block_status_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, block_status_frames[direction & DIRECTION_MASK], 0);
            activity_status = &g_dungeon_status;
            activity_status->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            dungeon_status = &g_dungeon_status;
            if (dungeon_status->flags & TURN_ACTORS_MOVE) {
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
                update_carried_block(body, position, sprite, actor);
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
                update_actor_status_and_mp(actor);
            } else {
                update_actor_status_and_mp(actor);
            }
            on_actor_status_updated(actor);
            if (actor->creature.mp == 0) {
                return;
            }
            sprite->frameTable = block_status_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, block_status_frames[direction & DIRECTION_MASK], 0);
            dungeon_status->activity_counts.parts.pending_action_count++;
        }
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_block_turn;

        return;
    default:
        return;
    }
}

/*
 * Follows the carrier while the actor is lifted, swapping the alternate frames back if it is awake and has MP. Once
 * set down, resumes its turn actions if the floor trap check is positive.
 */
void update_carried_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_block_turn;
        }
    } else if ((sprite->frameTable == block_sleep_direction_frames) &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, block_move_direction_frames, actor->creature.facing);
    }
}

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_block_turn;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_block_turn when it
 * returns nonzero.
 */
void settle_block_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_block_turn;
    }
}

/*
 * Runs update_actor_random_warp and installs update_block_turn when it returns
 * nonzero.
 */
void update_block_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_block_turn;
    }
}

/* Runs update_actor_fade_in and installs update_block_turn when it returns nonzero. */
void update_block_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite) != 0) {
        body->action_callback.handler = update_block_turn;
    }
}

/* Rotates the primitive, scales its color by remaining lifetime, and flags it for removal on timeout. */
void fade_timed_primitive_effect(TimedPrimitiveFade *effect, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    sprite->angle_z += 0x320;
    sprite->color.c.r =
        (effect->red * effect->ticks) / 5;
    sprite->color.c.g =
        (effect->green * effect->ticks) / 5;
    sprite->color.c.b =
        (effect->blue * effect->ticks) / 5;

    effect->ticks--;
    if (effect->ticks <= 0) {
        ObjectFlagBlock *global_flags = &object_flag_block;

        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags->flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a small gray fading sprite 40 units above the source position, with the supplied scale and
 * a random rotation. */
void create_randomized_rotated_effect(RadialBandSegment *unused_context, ObjectPosition *source_pos,
                                      SpriteFrameState *unused_sprite, s16 scale) {
    ObjectNodeHeader *effect;
    TimedPrimitiveFade *fade;
    SpriteFrameState *effect_sprite;
    ObjectPosition *effect_pos;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        fade = NODE_BODY(effect);
        fade->ticks = 5;
        effect->update_callback = fade_timed_primitive_effect;
        register_node(effect, project_sprite_chain);
        effect_sprite = effect->sprite;
        effect_sprite->tpage_abr = BLEND_ADD_QUARTER;
        effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_pos = effect->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i - 40;
        effect_sprite = effect->sprite;
        effect_sprite->depth_bias = 6;
        effect_sprite->scale_x = effect_sprite->scale_y = scale;
        fade->green = BLOCK_BURST_GRAY;
        fade->blue = BLOCK_BURST_GRAY;
        fade->red = BLOCK_BURST_GRAY;
        effect_sprite->color.c.b = BLOCK_BURST_GRAY;
        effect_sprite->color.c.g = BLOCK_BURST_GRAY;
        effect_sprite->color.c.r = BLOCK_BURST_GRAY;
        effect_sprite->angle_z = rand() & ANGLE_MASK;
        fade->sprite_source = block_rotated_effect_sprite_source_template;
        effect_sprite->source = &fade->sprite_source;
    }
}

/* Projects an effect quad, checks its screen bounds and depth, and queues visible shaded polygons. */
void project_visible_effect_quad(RadialBandSegment *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 s16 depth_bias) {
    GpuContext *render_state;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    POLY_G4 *packet;
    u8 *texture;
    s32 ot_index;
    u16 render_flags;
    u16 texture_page;
    u8 primitive_code;
    GameWork *render_state_ptr = &g_game_work;
    MATRIX current_matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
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
    ReadRotMatrix(&current_matrix);
    CompMatrix(&current_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = sprite->source;
    scratch->render_flags = sprite->flags;
    mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = mode + 1;
    texture_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0);
    SetDrawMode(mode, 0, GPU_DITHER_OFF, texture_page, NULL);

    addPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);

    render_state = g_game_work.draw_buffer;
    packet = render_state->packetCursor;
    render_state->packetCursor = packet + 1;

    scratch->vertices[0].vx = body->vertices[0].x;
    scratch->vertices[1].vx = body->vertices[1].x;
    scratch->vertices[2].vx = body->vertices[2].x;
    scratch->vertices[3].vx = body->vertices[3].x;
    scratch->vertices[0].vy = body->vertices[0].y;
    scratch->vertices[1].vy = body->vertices[1].y;
    scratch->vertices[2].vy = body->vertices[2].y;
    scratch->vertices[3].vy = body->vertices[3].y;
    scratch->vertices[0].vz = body->vertices[0].z;
    scratch->vertices[1].vz = body->vertices[1].z;
    scratch->vertices[2].vz = body->vertices[2].z;
    scratch->vertices[3].vz = body->vertices[3].z;

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                           (s32 *)&packet->x0, (s32 *)&packet->x1, (s32 *)&packet->x2, (s32 *)&packet->x3,
                           &scratch->depth_cue, &scratch->gte_flag) -
               depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
            SPRITE_ON_SCREEN(packet->x1, packet->y1) |
            SPRITE_ON_SCREEN(packet->x2, packet->y2) |
            SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
            sprite->flags &= ~SPRITE_OFFSCREEN;
            primitive_code = texture[SPRITE_PART_CODE_OFFSET];
            sprite->color.c.cd = primitive_code;
            render_flags = scratch->render_flags;
            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                sprite->color.c.cd = (render_flags & SPRITE_SEMI_TRANS) ? (primitive_code | GPU_CODE_SEMI_TRANS)
                                                                        : (primitive_code & GPU_CODE_CLEAR_SEMI_TRANS);
            }

            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red0 = body->vertex_colors[0].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red1 = body->vertex_colors[1].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red2 = body->vertex_colors[2].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red3 = body->vertex_colors[3].word;
            SetPolyG4(packet);
            packet->code |= GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode = render_state_ptr->draw_buffer->packetCursor;
            render_state_ptr->draw_buffer->packetCursor = mode + 1;
            texture_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(mode, 0, GPU_DITHER_OFF, texture_page, NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }

    PopMatrix();
}

/* Traverses linked effect nodes and projects each node's visible quad into render packets. */
s32 project_linked_effect_quads(RadialBandSegment *segment, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    for (;;) {
        project_visible_effect_quad(segment, position, sprite, 0);
        next = NODE_HEADER(segment)->chain_next;
        segment = NODE_BODY(next);
        if (next == NULL) break;
        position = next->position;
        sprite = next->sprite;
    }
    return 0;
}

/* Updates one band segment: fades it in, flashes segments 3 to 0 in turn, then drifts and fades it. Segment 0 also
 * throws seven gray sprites. */
void update_radial_effect_band(RadialBandSegment *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 red;
    s16 burst_index;
    s16 age;
    u8 green;
    u8 blue;
    u8 fade_level;

    switch (effect->phase) {
    case RADIAL_BAND_FADE_IN:
        age = ++effect->age;
        if (age >= effect->fade_in_delay) {
            if (age - effect->fade_in_delay < 7) {
                red = (effect->base_r * (age - effect->fade_in_delay)) / 6;
                effect->vertex_colors[0].c.r = effect->vertex_colors[1].c.r =
                    effect->vertex_colors[2].c.r = effect->vertex_colors[3].c.r = red;
                green = (effect->base_g * (effect->age - effect->fade_in_delay)) / 6;
                effect->vertex_colors[0].c.g = effect->vertex_colors[1].c.g =
                    effect->vertex_colors[2].c.g = effect->vertex_colors[3].c.g = green;
                blue = (effect->base_b * (effect->age - effect->fade_in_delay)) / 6;
                effect->vertex_colors[0].c.b = effect->vertex_colors[1].c.b =
                    effect->vertex_colors[2].c.b = effect->vertex_colors[3].c.b = blue;
            }
        }
        if (effect->age >= 34) {
            effect->phase++;
        }
        break;
    case RADIAL_BAND_HOLD:
        if (effect->segment < RADIAL_FLASH_SEGMENT_COUNT) {
            effect->age++;
            if (effect->age + effect->segment == 0x2D) {
                effect->vertex_colors[3].c.b = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[2].c.b = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[1].c.b = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[0].c.b = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[3].c.g = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[2].c.g = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[1].c.g = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[0].c.g = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[3].c.r = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[2].c.r = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[1].c.r = COLOR_NEUTRAL_LEVEL;
                effect->vertex_colors[0].c.r = COLOR_NEUTRAL_LEVEL;
            } else {
                u8 base_red = effect->base_r;
                u8 base_green = effect->base_g;
                u8 base_blue = effect->base_b;
                effect->vertex_colors[0].c.r = effect->vertex_colors[1].c.r =
                    effect->vertex_colors[2].c.r = effect->vertex_colors[3].c.r = base_red;
                effect->vertex_colors[0].c.g = effect->vertex_colors[1].c.g =
                    effect->vertex_colors[2].c.g = effect->vertex_colors[3].c.g = base_green;
                effect->vertex_colors[0].c.b = effect->vertex_colors[1].c.b =
                    effect->vertex_colors[2].c.b = effect->vertex_colors[3].c.b = base_blue;
            }
        }

        if (effect->ticks_left < 12) {
            effect->phase++;
            effect->velocity_x = (effect->vertices[0].x + effect->vertices[3].x) << 15;
            effect->velocity_y = (effect->vertices[0].y + effect->vertices[3].y) << 15;
            effect->velocity_z = (effect->vertices[0].z + effect->vertices[3].z + 0x40) << 15;
            if (effect->segment == RADIAL_BURST_EMITTER_SEGMENT) {
                for (burst_index = 1; burst_index < 8; burst_index++) {
                    create_randomized_rotated_effect(effect, position, sprite, (burst_index << 26) >> 16);
                }
            }
        }
        break;
    case RADIAL_BAND_FADE_OUT:
        fade_level = (effect->base_r * effect->ticks_left) / 10;
        effect->vertex_colors[3].c.b = fade_level;
        effect->vertex_colors[2].c.b = fade_level;
        effect->vertex_colors[1].c.b = fade_level;
        effect->vertex_colors[0].c.b = fade_level;
        effect->vertex_colors[3].c.g = fade_level;
        effect->vertex_colors[2].c.g = fade_level;
        effect->vertex_colors[1].c.g = fade_level;
        effect->vertex_colors[0].c.g = fade_level;
        effect->vertex_colors[3].c.r = fade_level;
        effect->vertex_colors[2].c.r = fade_level;
        effect->vertex_colors[1].c.r = fade_level;
        effect->vertex_colors[0].c.r = fade_level;
        position->x.v += effect->velocity_x;
        position->y.v += effect->velocity_y;
        position->z.v += effect->velocity_z;
        break;
    }

    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates three bands of eight colored radial segments around the supplied position. */
void create_radial_effect_bands(ActorRecord *owner, ObjectPosition *origin, SpriteFrameState *unused_sprite) {
    s16 band;

    owner->action_data.halves.low = 0;

    for (band = 0; band < RADIAL_BAND_COUNT; band++) {
        s16 segment;

        for (segment = 0; segment < RADIAL_SEGMENT_COUNT; segment++) {
            s16 end_radius = 0;
            s16 start_radius = 0;
            s32 last_band;
            ObjectNodeHeader *effect;

            if (band == RADIAL_BAND_BASE) {
                start_radius = 24;
            }

            last_band = RADIAL_BAND_CAP;
            if (band == RADIAL_BAND_WALL) {
                start_radius = 24;
                end_radius = 24;
            }
            if (band == last_band) {
                start_radius = 0;
                end_radius = 24;
            }

            effect = alloc_flagged_object_node(NODE_WITH_SPRITE);
            if (effect != NULL) {
                s32 shade_offset = band * 0x10;
                s32 trig_value;
                s32 product;
                s32 last_band_index;
                s16 end_z;
                s16 start_z;
                SpriteFrameState *render_state;
                RadialBandSegment *body;
                ObjectPosition *position;
                s16 max_delay;
                s32 start_angle;
                s32 end_angle;

                body = NODE_BODY(effect);

                body->ticks_left = 66;
                max_delay = RADIAL_LAST_CREATION_INDEX;
                body->age = 0;
                body->segment = segment;

                body->fade_in_delay =
                    max_delay - owner->action_data.halves.low;
                effect->update_callback = update_radial_effect_band;
                register_node(effect, project_linked_effect_quads);

                render_state = effect->sprite;
                render_state->tpage_abr = BLEND_ADD;
                render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

                position = effect->position;
                position->x.v =
                    origin->x.v;
                position->y.v =
                    origin->y.v;
                position->z.v =
                    origin->z.v + 0x200000;

                render_state = effect->sprite;
                render_state->scale_x = render_state->scale_y = ONE;
                render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;

                body->base_r =
                    (rand() & 0x1F) + 0x10 + shade_offset;
                body->base_g =
                    (rand() & 0x1F) + 0x10 + shade_offset;
                body->base_b =
                    (rand() & 0x1F) + 0x10 + shade_offset;

                if ((segment == RADIAL_SEGMENT_FLASH_DIM) || (segment == RADIAL_SEGMENT_STEADY_DIM)) {
                    body->base_r += 0x0A;
                    body->base_g += 0x0A;
                    body->base_b += 0x0A;
                }
                if ((segment == 2) || (segment == 5)) {
                    body->base_r += 0x14;
                    body->base_g += 0x14;
                    body->base_b += 0x14;
                }
                if (segment >= RADIAL_SEGMENT_FLASH_PEAK && segment <= RADIAL_SEGMENT_STEADY_PEAK) {
                    body->base_r += 0x1E;
                    body->base_g += 0x1E;
                    body->base_b += 0x1E;
                }

                __builtin_memcpy(body->sprite_source, block_radial_band_sprite_source_template,
                                 sizeof(body->sprite_source));

                end_angle = (segment + 1) * ANGLE_STEP;
                render_state->source = body->sprite_source;

                product = start_radius * rcos(end_angle);
                start_angle = segment * ANGLE_STEP;
                body->vertices[0].x = product >> 12;
                product = start_radius * rcos(start_angle);
                body->vertices[1].x = product >> 12;
                trig_value = rcos(end_angle);
                product = end_radius * trig_value;
                body->vertices[2].x = product >> 12;
                product = end_radius * rcos(start_angle);
                body->vertices[3].x = product >> 12;
                product = start_radius * rsin(end_angle);
                body->vertices[0].y = product >> 12;
                product = start_radius * rsin(start_angle);
                body->vertices[1].y = product >> 12;
                product = end_radius * rsin(end_angle);
                body->vertices[2].y = product >> 12;
                product = end_radius * rsin(start_angle);
                body->vertices[3].y = product >> 12;

                end_z = 0;
                start_z = end_z;

                if (band == RADIAL_BAND_BASE) {
                    start_z = -20;
                }

                last_band_index = RADIAL_BAND_CAP;
                if (band == RADIAL_BAND_WALL) {
                    start_z = -46;
                    end_z = -20;
                }
                if (band == last_band_index) {
                    start_z = -66;
                    end_z = -46;
                }
                body->vertices[0].z = body->vertices[1].z = start_z;
                body->vertices[2].z = body->vertices[3].z = end_z;
            }

            owner->action_data.halves.low++;
        }
    }
}

/* Puts the monster into the replacement state with no turns left; once the choosing is over and no dungeon activity
 * is pending, clears its handler and counts a pending action. */
void begin_block_replacement(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                             ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    body->action_callback.handler = begin_block_replacement;
    body->action_id = MONSTER_STATE_REPLACEMENT;
    body->action_phase = ACTOR_REPLACE_DELAY;
    actor->creature.pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = MONSTER_STATE_REPLACEMENT;
        body->action_phase = ACTOR_REPLACE_DELAY;
        entity_load_phase = ENTITY_LOAD_BEGIN;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* When the animation ends or the sprite is off screen, unlinks it, restores the view tint over 16 updates and
 * removes the effect. */
void finish_sprite_and_restore_tint(MonsterTintTransition *task, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;

    if (task->phase == MONSTER_TINT_PLAY_OVERLAY) {
        block_transition_sprite_source = sprite->source;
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

/* Turns the actor to the front, loads the effects, tints the view and plays an overlay, then takes the actor off the
 * map and has its replacement loaded. */
void update_block_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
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
        run_cd_image_commands(&block_image_commands, &block_image_load_done, IMAGE_QUEUE_READ);
        body->action_data.halves.low = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (block_image_load_done == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(&block_image_commands, &block_image_load_done, IMAGE_EXECUTE_STREAM);
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        block_cue_seek_done = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &block_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 16;
        body->action_phase++;
        create_radial_effect_bands(body, position, sprite);
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            cue_seek_done = block_cue_seek_done;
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
        node->update_callback = finish_sprite_and_restore_tint;
        register_node(node, project_sprite_chain);
        body->tail.scratch.block.effect = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        node->position->z.v = position->z.v;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % REPLACEMENT_EFFECT_COUNT;
        }
        select_record_entry_and_value(
            effect_sprite, block_cd_effect_resource_offsets[effect_index] + dungeon_resource_buffer.image_pack, 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = body->tail.scratch.block.effect;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, block_transition_sprite_source, block_fade_vertex_y_offset,
                                               &monster_replacement_complete) == NULL) {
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
 * Runs resolve_actor_floor_trap_once and installs update_block_turn when it returns
 * positive.
 */
void update_block_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING)
        body->action_callback.handler = update_block_turn;
}

/*
 * Runs check_grounded_and_enable_hover and installs update_block_turn when it returns
 * nonzero.
 */
void resume_actor_after_action_flag(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor) != 0)
        body->action_callback.handler = update_block_turn;
}
