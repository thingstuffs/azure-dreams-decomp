#include "engine/graphics/sprite_animation.h"
#include "shared/entity.h"
#include "engine/entity/effect_slots.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Univern actor spawning, linked displays, movement, attacks, and spell effects. */
#include "dungeon/actor.h"
#include "engine/cd.h"
#include "dungeon/monster/univern.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "slus/data.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/level/tile.h"

ActorRecord *(*const univern_spawn_entry)(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_univern;
void (*const univern_update_entry)(ActorRecord *actor, ObjectPosition *motion,
                                   SpriteFrameState *object) = update_univern_motion_and_facing;
#include "dungeon/monster/univern.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/room_flags.h"

/* Animation attachment shared by BlockSpriteBody.source_id and the Univern draw callback. */
#define UNIVERN_SPELL_SOURCE_ID 1 /* Attach the spell sprite block to the matching part of Univern’s animation */

/* Creates Univern, which may start asleep when it has no spawn flags, adds its hidden child sprite and tries to
 * place it. */
ActorRecord *spawn_univern(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;
    s32 child_index;
    s32 entry_index;

    actor = NULL;
    node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_univern_motion_and_facing;
        actor->creature.species = MONSTER_UNIVERN;
        register_node(node, project_sprite_chain);

        position = node->position;
        position->z.w.i = spawn_height;
        body = actor;
        sprite = node->sprite;
        sprite->frameTable = univern_direction_frames;
        sprite->tile_x = tile_x;
        sprite->tile_y = tile_y;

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
                    sprite->frameTable = univern_sleep_direction_frames;
                }
            }
        }

        init_actor_sprite_and_animation(node, position, sprite, spawn_flags);

        child_index = 0;
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = update_univern_turn;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->height_offset.parts.high = -48;
        body->tail.scratch.univern.bob_frame = 0;
        body->action_count = 1;
        body->action_state_flags |= UNIVERN_HOVER_SETTLED;

        do {
            ObjectNodeHeader *child = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);

            body->action_data.nodes[child_index] = child;
            if (child != NULL) {
                BlockSpriteBody *block = NODE_BODY(child);

                block->entry_count = 1;
                for (entry_index = 0; entry_index < block->entry_count; entry_index++) {
                    SpriteFrameState *entry = &block->entries[entry_index];
                    struct SpriteBundle **bundle;

                    block->flags |= BLOCK_SPRITES_HIDDEN;
                    bundle = sprite->animation_resource;
                    entry->tpage_abr = BLEND_ADD;
                    entry->color.word = COLOR_NEUTRAL;
                    entry->animation_resource = bundle;
                    body->action_data.nodes[child_index]->update_callback = child_object_update_address;
                    SELECT_VIEW_FRAMES(entry, univern_spell_effect_direction_frames, actor->creature.facing);
                    block->source_id = UNIVERN_SPELL_SOURCE_ID;
                    set_animation_part_draw_callback_by_id(sprite, draw_sprite_effect_quads, UNIVERN_SPELL_SOURCE_ID);
                    block->owner_flags = &node->flags;
                }
            }
        } while (++child_index < body->action_count);
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}
#include "dungeon/monster/univern.h"

/* Lower Z raises Univern when it flies too close to the floor. */
#define ADJUST_UNIVERN_CLEARANCE(height_offset, floor_offset) { \
    if ((height_offset) > (floor_offset) - UNIVERN_MIN_CLEARANCE) { \
        (height_offset) -= HOVER_STEP; \
    } else if ((floor_offset) - UNIVERN_MAX_CLEARANCE > (height_offset)) { \
        (height_offset) += HOVER_STEP; \
    } \
}

/* Runs actor callbacks and updates facing, animation, bobbing height, movement, and terrain contact. */
void update_univern_motion_and_facing(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 turn_flags = g_dungeon_status.flags;
    s32 bob = 0;
    ActorRecord *actor_state = actor;
    s16 previous_turn_updates;
    s16 direction;
    s16 floor_offset;
    s16 new_ground_height;
    s32 ground_offset;
    s32 bob_wave;
    ActorActionHandler callback;
    u8 *animation_table;
    u16 sprite_flags;
    u16 action_state_flags;
    u16 saved_action_state_flags;

    if (turn_flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback = actor->action_callback.handler;
        if (early_callback == update_univern_turn) {
            early_callback(actor, position, sprite, actor);
            return;
        } else {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    }

    previous_turn_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, position, sprite, actor) != 0) {
        return;
    }

    callback = actor->action_callback.handler;
    if (callback != NULL) {
        callback(actor, position, sprite, actor);
    }
    univern_callbacks[actor->action_id](actor, position, sprite, actor);
    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, position, sprite, actor);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (!(actor->creature.state_flags & ACTOR_HOVERING) &&
        !(actor->action_state_flags & ACTION_NO_GRAVITY)) {
        position->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    } else {
        actor->fall_ticks = 0;
    }
    actor->height_offset.value += position->velocity_z.v;
    sprite_flags = sprite->flags;

    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        u32 flip_flags;

        direction = VIEW_DIRECTION(actor_state->creature.facing);
        if (actor->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite, facing_frames[direction],
                                   sprite->frame_index);
            actor->sprite_direction = direction;
        }
        if (dir_sprite_flag[direction] != 0) {
            flip_flags = sprite->flags | SPRITE_FLIP_X;
        } else {
            flip_flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = flip_flags;
        if (actor->action_id != ACTOR_STATE_DEFEAT) {
            apply_actor_status_tint(actor_state->creature.state_flags, &sprite->color);
        }

        if (!(actor_state->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            actor_state->creature.state_flags &= ~ACTOR_HOVERING;
        }

        actor_state->creature.state_flags &= ~ACTOR_GROUNDED;
        if ((actor_state->creature.state_flags & ~ACTOR_GROUNDED) & ACTOR_HOVERING) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                action_state_flags = actor->action_state_flags;
                if (action_state_flags & UNIVERN_CLIP_ENDED) {
                    actor->action_state_flags = action_state_flags & ~UNIVERN_CLIP_ENDED;
                    animation_table = sprite->frameTable;
                    if (animation_table == univern_alt_direction_frames) {
                        SELECT_VIEW_FRAMES(sprite, univern_direction_frames, actor_state->creature.facing);
                    } else if (animation_table == univern_direction_frames) {
                        SELECT_VIEW_FRAMES(sprite, univern_alt_direction_frames, actor_state->creature.facing);
                    }
                }
                if (sprite->flags & SPRITE_ANIM_DONE) {
                    actor->action_state_flags |= UNIVERN_CLIP_ENDED;
                    if (sprite->frameTable == univern_direction_frames) {
                        actor->tail.scratch.univern.bob_frame = 0;
                    }
                }
                bob_wave = rsin((actor->tail.scratch.univern.bob_frame * ANGLE_FULL_TURN) / UNIVERN_BOB_PERIOD);
                bob = bob_wave >> UNIVERN_BOB_SHIFT;
                if (actor->action_id == ACTOR_STATE_SPELL) {
                    bob = bob_wave >> UNIVERN_SPELL_BOB_SHIFT;
                }
                actor->tail.scratch.univern.bob_frame++;
            }

            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                floor_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             actor_state->creature.ground_height - HEIGHT_STEP) -
                               actor_state->creature.ground_height;
                ADJUST_UNIVERN_CLEARANCE(actor->height_offset.parts.high, floor_offset);
            }
        } else {
            saved_action_state_flags = actor->action_state_flags;
            actor->tail.scratch.univern.bob_frame = 0;
            actor->action_state_flags = saved_action_state_flags & ~UNIVERN_CLIP_ENDED;
            if (!(saved_action_state_flags & ACTION_NO_GRAVITY)) {
                ground_offset = (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                               actor_state->creature.ground_height - HEIGHT_STEP)) -
                                actor_state->creature.ground_height;
                if (ground_offset < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = ground_offset;
                    actor->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    actor_state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (!(sprite_flags & SPRITE_ANIM_PAUSED)) {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        } else {
            sprite->flags = sprite_flags & ~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        actor_state->creature.state_flags &= ~ACTOR_GROUNDED;

        if (!((actor_state->creature.state_flags & ~ACTOR_GROUNDED) & ACTOR_HOVERING)) {
            actor->tail.scratch.univern.bob_frame = 0;
            actor->height_offset.parts.high -= bob;
            bob = 0;
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_offset = (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                               actor_state->creature.ground_height - HEIGHT_STEP)) -
                                actor_state->creature.ground_height;
                if (ground_offset < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = ground_offset;
                    actor->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    actor_state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                action_state_flags = actor->action_state_flags;
                if (action_state_flags & UNIVERN_CLIP_ENDED) {
                    actor->action_state_flags = action_state_flags & ~UNIVERN_CLIP_ENDED;
                    animation_table = sprite->frameTable;
                    if (animation_table == univern_alt_direction_frames) {
                        SELECT_VIEW_FRAMES(sprite, univern_direction_frames, actor_state->creature.facing);
                    } else if (animation_table == univern_direction_frames) {
                        SELECT_VIEW_FRAMES(sprite, univern_alt_direction_frames, actor_state->creature.facing);
                    }
                }
                if (sprite->flags & SPRITE_ANIM_DONE) {
                    actor->action_state_flags |= UNIVERN_CLIP_ENDED;
                    if (sprite->frameTable == univern_direction_frames) {
                        actor->tail.scratch.univern.bob_frame = 0;
                    }
                }
                bob_wave = rsin((actor->tail.scratch.univern.bob_frame * ANGLE_FULL_TURN) / UNIVERN_BOB_PERIOD);
                bob = bob_wave >> UNIVERN_BOB_SHIFT;
                if (actor->action_id == ACTOR_STATE_SPELL) {
                    bob = bob_wave >> UNIVERN_SPELL_BOB_SHIFT;
                }
                actor->tail.scratch.univern.bob_frame++;
            }

            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                floor_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             actor_state->creature.ground_height - HEIGHT_STEP) -
                               actor_state->creature.ground_height;
                ADJUST_UNIVERN_CLEARANCE(actor->height_offset.parts.high, floor_offset);
            }
        }

        actor->tail.scratch.univern.bob_frame = 0;
        actor->action_state_flags &= ~UNIVERN_CLIP_ENDED;
    }

    if (actor_state->creature.state_flags & ACTOR_REFRESH_GROUND) {
        actor_state->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        new_ground_height = (sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                           actor_state->creature.ground_height - HEIGHT_STEP));
        if (new_ground_height < TERRAIN_NO_FLOOR) {
            actor->height_offset.parts.high += actor_state->creature.ground_height - new_ground_height;
            actor_state->creature.ground_height = new_ground_height;
        }
    }
    position->z.w.i = actor_state->creature.ground_height + actor->height_offset.parts.high + bob;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
#include "dungeon/monster/univern.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void update_univern_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 facing_flags;
    u32 state_flags;
    s8 room_index;
    u16 action_flags;
    ActorActionHandler resume_handler;
    s16 target_angle;
    ActorRecord *primary_actor;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_univern_stored_path(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == univern_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, univern_reset_direction_frames, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == univern_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = UNIVERN_SLEEP_WAIT;
            body->action_callback.handler = NULL;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, univern_reset_direction_frames) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }

        if ((sprite->frameTable != univern_direction_frames) &&
            (sprite->frameTable != univern_alt_direction_frames)) {
            body->tail.scratch.univern.bob_frame = 0;
            sprite->frameTable = univern_alt_direction_frames;
            select_sprite_entry(
                sprite, univern_alt_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                body->tail.scratch.univern.bob_frame);
        }

        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, univern_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->tail.scratch.univern.bob_frame = 0;
            update_carried_univern(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }

    room_index = ((s8)find_active_room_at_tile((u8)(sprite->tile_x), (u8)(sprite->tile_y)));
    sprite->room_index = room_index;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x &&
             sprite->tile_y == reference_tile_object.tile_y)) {
            choose_univern_move(body, position, sprite, actor);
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
            if (resolve_univern_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                choose_univern_move(body, position, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {

        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_univern_attack(body, position, sprite, actor) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_univern_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            target_angle =
                get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                     reference_tile_object.tile_y, &facing_flags);
            primary_actor = primary_actor_record;
            actor->creature.facing = target_angle;
            if (primary_actor->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(actor);
                return;
            }
            resume_handler = update_univern_turn;
            begin_actor_spell_action(body, position, sprite, univern_spell_start_direction_frames, resume_handler);
            return;

        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            resume_handler = update_univern_turn;

            begin_actor_spell_action(body, position, sprite, univern_spell_start_direction_frames, resume_handler);
            return;

        case TURN_ACTION_UNUSED:
        case TURN_ACTION_SPECIAL_2:
        case TURN_ACTION_MOVE:
        default:
            choose_univern_move(body, position, sprite, actor);
            return;
        }
    }

    state_flags = actor->creature.state_flags;
    if (state_flags & ACTOR_PLAYER_SIDE) {
        return;
    }
    if (room_index >= 0) {
        if (dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM) {
            return;
        }
    }
    if (state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) {
        return;
    }

    if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                  reference_tile_object.tile_y) == 0) {
        return;
    }
    actor->creature.facing = get_rounded_facing_and_rounding_flag(
        sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
}
#include "dungeon/monster/univern.h"

/* Advances one stored path step, updates occupied tiles and facing, and sets the movement delay. */
void advance_univern_stored_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    s32 step_count;
    u8 *direction_table;
    s32 old_x;
    s32 old_y;
    s32 new_x;
    s32 new_y;
    s32 occupancy_mask;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    direction_table = sprite->frameTable;
    if (direction_table != univern_direction_frames && direction_table != univern_alt_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, univern_alt_direction_frames, actor->creature.facing);
        body->tail.scratch.univern.bob_frame = 0;
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    occupancy_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        occupancy_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, occupancy_mask);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    occupancy_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        occupancy_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, occupancy_mask);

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
#include "dungeon/monster/univern.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/monster/path_choice.h"

/* Univern can enter hover-only tiles, in formation and on detours. */
void choose_univern_move(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_univern_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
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
#include "dungeon/monster/univern.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        SELECT_VIEW_FRAMES(sprite, univern_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}
#include "dungeon/monster/univern.h"

/* Starts the monster's attack in its current frames with gravity off, once it gets the action slot; a pending turn
 * is used up. */
void begin_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
#include "dungeon/monster/univern.h"

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_univern_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_univern_move(entity, position, sprite, entity);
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
        choose_univern_move(entity, position, sprite, entity);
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
#include "dungeon/monster/univern.h"

/* Moves a hovering monster to its tile. On arrival it pays the MP of a step and its status timers run on; unless a
 * floor trap goes off, it goes back to its behavior. In fast turns it is put at hover height at once.
 */
void walk_univern_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_univern_turn;
            /* In a fast turn the height is set to HOVER_HEIGHT; the hover update moves it back toward its usual
             * range in later frames. */
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.parts.high = HOVER_HEIGHT;
            }
        }
    } else if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
    }
}
#include "dungeon/monster/univern.h"

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_univern(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_univern_turn;
    }
}
#include "dungeon/monster/univern.h"

/* ActorRecord.action_phase of the attack. */
enum UnivernAttackPhase {
    UNIVERN_ATTACK_BEGIN = 0, /* wait for the end of the running frames, then draw back and take off; off screen do the damage at once and go to RETURN */
    UNIVERN_ATTACK_RISE = 1, /* rise faster for four ticks */
    UNIVERN_ATTACK_HOVER = 2, /* slow down and hover */
    UNIVERN_ATTACK_DIVE = 3, /* dive and do the damage */
    UNIVERN_ATTACK_LAND = 4, /* come down until the end of the frames */
    UNIVERN_ATTACK_RETURN = 0xFF, /* glide to the tile centre, spend MP, give control back */
};

/* Animates a backward hop and forward attack, applies damage, then recenters the actor and spends MP. */
void update_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 step_x;
    s32 step_y;
    s32 phase_ticks;
    s32 state;
    s32 dir_offset;
    s32 rise;
    s32 return_x_speed;
    s32 return_y_speed;
    s32 current;
    ActorRecord *turn_actor;
    u16 sprite_flags;
    short *dir_x;
    short *dir_y;

    dir_x = dir_step_x;
    dir_offset = FACING_DIRECTION(actor->creature.facing);
    step_x = dir_x[dir_offset];
    dir_y = dir_step_y;
    step_y = dir_y[dir_offset];
    state = body->action_phase;
    body->action_timer--;

    switch (state) {
    case UNIVERN_ATTACK_BEGIN:
        sprite_flags = sprite->flags;
        turn_actor = actor;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            body->action_phase = UNIVERN_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(turn_actor, sprite, turn_actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        if (!(sprite_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        SELECT_VIEW_FRAMES(sprite, univern_attack_windup_direction_frames, actor->creature.facing);
        position->velocity_x.v = (-step_x) << 18;
        position->velocity_y.v = (-step_y) << 18;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        body->action_timer = 4;
        position->velocity_z.v = WORLD_UNITS(-3) / 2;
        body->action_phase++;
        return;

    case UNIVERN_ATTACK_RISE:
        rise = position->velocity_z.v;
        position->velocity_z.v = rise + (rise >> 2);
        if (body->action_timer > 0)
            return;
        body->action_timer = 8;
        body->action_phase++;
        return;

    case UNIVERN_ATTACK_HOVER:
        position->velocity_x.v -= position->velocity_x.v >> 3;
        position->velocity_y.v -= position->velocity_y.v >> 3;
        position->velocity_z.v -= position->velocity_z.v >> 3;
        phase_ticks = 4;
        if (body->action_timer == phase_ticks) {
            position->velocity_x.v = 0;
            position->velocity_y.v = 0;
            position->velocity_z.v = 0;
            SELECT_VIEW_FRAMES(sprite, univern_attack_hover_direction_frames, actor->creature.facing);
        }
        if (body->action_timer > 0)
            return;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        body->action_timer = phase_ticks;
        position->velocity_x.v = (step_x << 18) + (step_x << 17);
        position->velocity_y.v = (step_y << 18) + (step_y << 17);
        SELECT_VIEW_FRAMES(sprite, univern_attack_lunge_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case UNIVERN_ATTACK_DIVE:
        body->height_offset.value += WORLD_UNITS(8);
        position->velocity_x.v += step_x << 18;
        position->velocity_y.v += step_y << 18;
        if (body->action_timer == 2) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_3);
        }
        turn_actor = actor;
        if (body->action_timer > 0)
            return;
        resolve_attack_damage_and_effects(turn_actor, sprite, turn_actor->creature.facing, ATTACK_ADJACENT_TILE);

        body->action_phase++;
        return;

    case UNIVERN_ATTACK_LAND:
        body->height_offset.value += WORLD_UNITS(8);
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        SELECT_VIEW_FRAMES(sprite, univern_attack_landing_direction_frames, actor->creature.facing);
        position->velocity_z.v = 0;
        body->height_offset.value = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_phase = UNIVERN_ATTACK_RETURN;
        return;

    case UNIVERN_ATTACK_RETURN:
        return_x_speed = sprite->tile_x << TILE_SHIFT;
        current = position->x.w.i;
        current -= TILE_SIZE / 2;
        return_x_speed -= current;
        return_x_speed <<= 15;
        return_x_speed >>= 1;
        position->velocity_x.v = return_x_speed;
        return_y_speed = sprite->tile_y << TILE_SHIFT;
        current = position->y.w.i;
        current -= TILE_SIZE / 2;
        return_y_speed -= current;
        return_y_speed <<= 15;
        return_y_speed >>= 1;
        position->velocity_y.v = return_y_speed;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        position->velocity_x.v = position->velocity_y.v = 0;
        actor->creature.state_flags |= ACTOR_HOVERING;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_univern_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        SELECT_VIEW_FRAMES(sprite, univern_alt_direction_frames, actor->creature.facing);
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
#include "dungeon/monster/univern.h"
#include "shared/spell_ids.h"

#define COPY_UNIVERN_TARGET_TILE(caster, target, tile_sprite) \
    { \
        (tile_sprite) = NODE_HEADER(target)->sprite; \
        (caster)->creature.target_tile_x = (tile_sprite)->tile_x; \
        (caster)->creature.target_tile_y = (tile_sprite)->tile_y; \
    }

/* Hover timing in tail.scratch.univern.bob_frame at the end of a spell. */
#define UNIVERN_SPELL_SETTLE_FRAME 2 /* Mark the hover settled at this point in the bob cycle */

/* Targets and starts a spell effect, waits for loading and animation, then restores movement and status. */
void update_univern_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    ActorAbility *ability;
    s32 state_index;
    s16 combined;
    ObjectNodeHeader *child;
    BlockSpriteBody *child_body;
    SpriteFrameState *child_sprite;

    combined = SPELL_CAST_NORMAL;
    state_index = body->action_phase;
    child = body->action_data.nodes[0];
    child_body = NODE_BODY(child);
    child_sprite = &child_body->entries[0];

    switch (state_index) {
    case ACTOR_WIND_UP_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                combined = SPELL_CAST_COMBINED;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                combined = SPELL_CAST_COMBINED;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                combined = SPELL_CAST_COMBINED;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        } else {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        }

        if (ability->id != SPELL_NONE) {
            ActorRecord *target_actor;
            SpriteFrameState *target_sprite;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (combined) {
                actor->creature.target = target_actor = primary_actor_record;
                COPY_UNIVERN_TARGET_TILE(actor, target_actor, target_sprite);
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                if ((target_actor = actor->creature.target) != NULL) {
                    COPY_UNIVERN_TARGET_TILE(actor, target_actor, target_sprite);
                }
            } else {
                s32 abs_y;
                s32 abs_x;

                actor->creature.target = scan_actor_along_heading(
                    actor, sprite->tile_x, sprite->tile_y, actor->creature.facing, SPELL_CAST_SCAN_TILES);
                abs_x = __builtin_abs(actor->creature.target_tile_x);
                abs_y = __builtin_abs(actor->creature.target_tile_y);
                actor->creature.target_tile_x = abs_x;
                actor->creature.target_tile_y = abs_y;
            }

            child_body->flags &= ~BLOCK_SPRITES_HIDDEN;
            SELECT_VIEW_FRAMES(child_sprite, univern_spell_effect_direction_frames, actor->creature.facing);
            if (!create_actor_spell_effect(actor, ability, combined, &body->action_state_flags)) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            create_scattered_sprite_spawner(position, 5);
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            body->action_phase++;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_univern_turn;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_WIND_UP_SPELL_WIND_UP:
        body->height_offset.parts.high += (-0x60 - body->height_offset.parts.high) >> 3;
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, univern_spell_cast_direction_frames, actor->creature.facing);
            body->action_timer = state_index;
            body->action_phase++;
        }
        return;

    case ACTOR_WIND_UP_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_WIND_UP_SPELL_FINISH:
        body->height_offset.parts.high +=
            (-0x30 - body->height_offset.parts.high) >> 3;
        body->action_timer--;
        if (body->action_timer <= 0 || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        if ((!(body->action_state_flags & UNIVERN_HOVER_SETTLED) &&
             body->tail.scratch.univern.bob_frame == UNIVERN_SPELL_SETTLE_FRAME) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_state_flags |= UNIVERN_HOVER_SETTLED;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        child_body->flags |= BLOCK_SPRITES_HIDDEN;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        actor->creature.state_flags |= ACTOR_HOVERING;

        if (sprite->frameTable != univern_direction_frames &&
            sprite->frameTable != univern_alt_direction_frames) {
            body->tail.scratch.univern.bob_frame = 0;
            body->action_state_flags &= ~UNIVERN_HOVER_SETTLED;
            sprite->frameTable = univern_direction_frames;
            select_sprite_entry(
                sprite,
                univern_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                body->tail.scratch.univern.bob_frame);
        }

        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        if (!(body->action_state_flags & UNIVERN_HOVER_SETTLED)) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = update_univern_turn;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates > 0) {
            actor->creature.pending_turn_updates--;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    default:
        return;
    }
}
#include "dungeon/monster/univern.h"
#include "shared/sprite_frame_state.h"

/* The monster takes a hit: applies the HP change, makes it slide and returns it to hovering on its tile, or starts
 * its defeat at zero HP. */
void update_univern_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 flight_timer;
    s32 direction;

    direction = FACING_DIRECTION(actor->creature.movement_facing);

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        if (actor->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, univern_defeat_direction_frames);
            return;
        }

        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        motion->velocity_x.v = dir_step_x[direction] << 18;
        motion->velocity_y.v = dir_step_y[direction] << 18;
        motion->velocity_z.v = WORLD_UNITS(4);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        body->action_phase++;

        flight_timer = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            flight_timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = flight_timer;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
        return;

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;

        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            body->action_phase = 0;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, univern_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        motion->velocity_z.v = WORLD_UNITS(-2);
        if (body->action_timer != 0) {
            s32 tile_delta;
            s32 position;

            tile_delta = sprite->tile_x << TILE_SHIFT;
            position = motion->x.w.i;
            position -= TILE_SIZE / 2;
            tile_delta -= position;
            tile_delta <<= 15;
            motion->velocity_x.v = tile_delta >> 1;
            tile_delta = sprite->tile_y << TILE_SHIFT;
            position = motion->y.w.i;
            position -= TILE_SIZE / 2;
            tile_delta -= position;
            tile_delta <<= 15;
            motion->velocity_y.v = tile_delta >> 1;
            motion->velocity_x.v += motion->velocity_x.v >> 1;
            motion->velocity_y.v += motion->velocity_y.v >> 1;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        body->height_offset.value = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        actor->creature.state_flags |= ACTOR_HOVERING;
        SELECT_VIEW_FRAMES(sprite, univern_alt_direction_frames, actor->creature.facing);

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = update_univern_turn;
        return;

    default:
        return;
    }
}
#include "dungeon/monster/univern.h"

/* Moves and fades the defeated actor, awards experience, clears tile occupancy, and unlinks the actor. */
void update_univern_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                           ActorRecord *actor) {
    s32 direction_offset;
    s32 offset_x;
    s32 offset_y;

    direction_offset = FACING_DIRECTION(actor->creature.movement_facing);
    offset_x = dir_step_x[direction_offset];
    offset_y = dir_step_y[direction_offset];

    switch (body->action_phase) {
    case ACTOR_DEFEAT_WAIT:
        position->velocity_x.v = offset_x << 16;
        position->velocity_y.v = offset_y << 16;
        position->velocity_z.v = WORLD_UNITS(1) / 2;
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase++;
    /* fallthrough */
    case ACTOR_DEFEAT_ANNOUNCE: {
        s32 property_flags;
        u32 entity_flags;

        property_flags = actor->creature.property_flags;
        if (property_flags & ACTOR_PARTY_MEMBER) {
            if (!(property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(actor);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);

        body->action_state_flags |= ACTION_NO_GRAVITY;
        entity_flags = actor->creature.state_flags;
        entity_flags &= ~ACTOR_GROUNDED;
        entity_flags &= ~ACTOR_HOVERING;
        actor->creature.state_flags = entity_flags;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->clut = -CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body->action_phase++;
        return;
    }
    case ACTOR_DEFEAT_PLAY_OUT:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        body->action_timer = COLOR_NEUTRAL_LEVEL;
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_FADE_OUT: {
        s32 tile_mask;
        u32 entity_flags;
        u32 tile_x;
        u32 tile_y;
        u8 brightness;

        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        brightness = body->action_timer;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        body->action_timer -= 16;
        if (body->action_timer >= 16) {
            return;
        }

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(actor);
        detach_record_and_update_slot_state(actor);

        entity_flags = actor->creature.state_flags;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (entity_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        unlink_entity_node(actor);
        NODE_MARK_REMOVE(actor);
    } break;
    }
}
#include "dungeon/monster/univern.h"

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_univern_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}
#include "dungeon/monster/univern.h"

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_univern_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}
#include "dungeon/monster/univern.h"

/*
 * Runs update_actor_hop_and_grow and installs update_univern_turn when it
 * returns nonzero.
 */
void update_univern_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = update_univern_turn;
    }
}
#include "dungeon/monster/univern.h"

/* Animates status entry and recovery, updates status timers and activity counts, then restores movement. */
void update_sleeping_univern(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    u32 clear_sleep_mask;
    u32 entity_flags;

    switch (body->action_phase) {
    case UNIVERN_SLEEP_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->height_offset.value = 0;
            SELECT_VIEW_FRAMES(sprite, univern_sleep_direction_frames, actor->creature.facing);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_phase = UNIVERN_SLEEP_WAIT;
            return;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        position->velocity_z.v = WORLD_UNITS(-8);
        SELECT_VIEW_FRAMES(sprite, univern_rest_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case UNIVERN_SLEEP_SINK:
        if (position->velocity_z.v < WORLD_UNITS(16)) {
            position->velocity_z.v += WORLD_UNITS(2);
        }
        if (body->height_offset.value < 0) {
            return;
        }
        body->height_offset.value = 0;
        position->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, univern_sleep_direction_frames, actor->creature.facing);
        update_actor_status_and_mp(actor);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase = UNIVERN_SLEEP_WAIT;
        return;

    case UNIVERN_SLEEP_WAIT:
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, univern_rest_direction_frames, actor->creature.facing);
            entity_flags = actor->creature.state_flags | ACTOR_HOVERING;
            actor->creature.state_flags = entity_flags;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                clear_sleep_mask = ~ACTOR_ASLEEP;
                break;
            }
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
        entity_flags = actor->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (entity_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->tail.scratch.univern.bob_frame = 0;
            update_carried_univern(body, position, sprite, actor);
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
            SpriteFrameState *player_sprite = &reference_tile_object;
            s8 room_index = sprite->room_index;

            if ((((room_index == player_sprite->room_index) && (room_index >= 0)) ||
                 (get_tile_chebyshev_distance(player_sprite, sprite) < WAKE_RANGE_TILES)) &&
                ((generate_random_value() & SLEEP_WAKE_ROLL_MASK) == 0)) {
                end_actor_status_effects(actor, STATUS_SLEEP);
            }
        }
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, univern_rest_direction_frames, actor->creature.facing);
        entity_flags = actor->creature.state_flags | ACTOR_HOVERING;
        actor->creature.state_flags = entity_flags;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            clear_sleep_mask = ~ACTOR_ASLEEP;
            break;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;

    case UNIVERN_SLEEP_WAKE:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, univern_reset_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case UNIVERN_SLEEP_GET_UP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_z.v = WORLD_UNITS(-8);
        body->tail.scratch.univern.bob_frame = 8;
        body->action_state_flags &= ~UNIVERN_HOVER_SETTLED;
        SELECT_VIEW_FRAMES(sprite, univern_alt_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_phase = UNIVERN_SLEEP_END;
        return;

    case UNIVERN_SLEEP_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_state_flags |= UNIVERN_HOVER_SETTLED;
        position->velocity_z.v = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        body->action_callback.handler = update_univern_turn;
        return;
    default:
        return;
    }

    actor->creature.state_flags = clear_sleep_mask & entity_flags;
    body->action_callback.handler = update_univern_turn;
}
#include "dungeon/monster/univern.h"

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_univern_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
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
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        sprite->frameTable = univern_rest_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, univern_rest_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            DungeonGlobalStatus *counter_state;

            sprite->frameTable = univern_reset_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, univern_reset_direction_frames[direction & DIRECTION_MASK], 0);
            actor->creature.state_flags |= ACTOR_HOVERING;
            counter_state = &g_dungeon_status;
            counter_state->activity_counts.parts.pending_action_count++;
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
            body->tail.scratch.univern.bob_frame = 0;
            update_carried_univern(body, saved_position, sprite, actor);
            return;
        }

        if (actor->creature.pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            ActorRecord *primary_actor = primary_actor_record;

            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->creature.mp == 0) {
            return;
        }

        sprite->frameTable = univern_reset_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, univern_reset_direction_frames[direction & DIRECTION_MASK], 0);
        actor->creature.state_flags |= ACTOR_HOVERING;
        dungeon_state->activity_counts.parts.pending_action_count++;

        body->action_phase++;
        return;

    case ACTOR_REST_END: {
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
        body->action_callback.handler = update_univern_turn;
        return;
    }

    default:
        return;
    }
}
#include "dungeon/monster/univern.h"

/* Follows the carrier while the actor is lifted, swapping its sleep frames back if it is awake and has MP. Once set
 * down, resumes Univern actions if the floor trap check is positive. */
void update_carried_univern(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_univern_turn;
    } else if (sprite->frameTable == univern_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, univern_direction_frames, actor->creature.facing);
    }
}
#include "dungeon/monster/univern.h"

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_univern(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_univern_turn;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_univern_turn
 * when it returns nonzero.
 */
void settle_univern_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = update_univern_turn;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs update_actor_random_warp and installs update_univern_turn when it
 * returns nonzero.
 */
void update_univern_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = update_univern_turn;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs update_actor_fade_in and installs update_univern_turn when it returns
 * nonzero.
 */
void update_univern_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite)) {
        body->action_callback.handler = update_univern_turn;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs resolve_actor_floor_trap_once and installs update_univern_turn when it
 * returns positive.
 */
void update_monster_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_univern_turn;
    }
}
#include "dungeon/monster/univern.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/tile_object.h"
#include "dungeon/effect/sprite.h"

/* Returns the monster to its normal behavior once it has landed, hovering again if it can.
 */
void finish_monster_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor) > 0) {
        body->action_callback.handler = update_univern_turn;
    }
}
