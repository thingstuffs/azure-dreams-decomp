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

ActorRecord *(*const resource17_slot0_entry0)(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_univern;
void (*const resource17_slot0_entry1)(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *object) = update_univern_motion_and_facing;
#include "dungeon/monster/univern.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/room_flags.h"

/* Creates a Univern actor and its linked directional display, then initializes status and tile placement. */
ActorRecord *spawn_univern(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;
    s32 child_index;
    s32 entry_index;

    actor = NULL;
    node = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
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

        initialize_actor_sprite_and_animation(node, position, sprite, spawn_flags);

        child_index = 0;
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = dispatch_univern_actions;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->height_offset.parts.high = -48;
        body->tail.scratch.univern.bob_frame = 0;
        body->action_count = 1;
        body->action_state_flags |= UNIVERN_HOVER_SETTLED;

        do {
            ObjectNodeHeader *child = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);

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
                    SELECT_VIEW_FRAMES(entry, univern_frame_set, actor->creature.facing);
                    block->source_id = 1;
                    set_animation_part_draw_callback_by_id(sprite, draw_sprite_effect_quads, 1);
                    block->owner_flags = &node->flags;
                }
            }
        } while (++child_index < body->action_count);
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}
#include "dungeon/monster/univern.h"

/* Runs actor callbacks and updates facing, animation, bobbing height, movement, and terrain contact. */
void update_univern_motion_and_facing(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *object)
{
    u16 initial_flags = g_dungeon_status.flags;
    s32 bob = 0;
    ActorRecord *actor_state = actor;
    s16 previous_index;
    s16 direction;
    s16 ground;
    s32 ground_offset;
    s32 bob_wave;
    s32 height;
    ActorActionHandler callback;
    u8 *animation_table;
    u16 status_flags;
    u16 movement_flags;

    if (initial_flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback = actor->action_callback.handler;
        if (early_callback == dispatch_univern_actions) {
            early_callback(actor, motion, object, actor);
            return;
        } else {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    }

    previous_index = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, motion, object, actor) != 0) {
        return;
    }

    callback = actor->action_callback.handler;
    if (callback != 0) {
        callback(actor, motion, object, actor);
    }
    univern_callbacks[actor->action_id](actor, motion, object, actor);
    if (previous_index != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, motion, object, actor);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (!(actor->creature.state_flags & ACTOR_HOVERING) &&
        !(actor->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    } else {
        actor->fall_ticks = 0;
    }
    actor->height_offset.value += motion->velocity_z.v;
    status_flags = object->flags;

    if (!(status_flags & SPRITE_OFFSCREEN)) {
        u32 flip_flags;

        ground_offset = (g_game_work.view.camera_rotation.parts.viewAngle + actor_state->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        direction = ground_offset & DIRECTION_MASK;
        if (actor->sprite_direction != direction) {
            u8 *facing_frames = object->frameTable;
            set_sprite_group_frame(object, facing_frames[direction],
                          object->frame_index);
            actor->sprite_direction = direction;
        }
        if (dir_sprite_flag[direction] != 0) {
            flip_flags = object->flags | SPRITE_FLIP_X;
        } else {
            flip_flags = object->flags & ~SPRITE_FLIP_X;
        }
        object->flags = flip_flags;
        if (actor->action_id != ACTOR_STATE_DEFEAT) {
            apply_actor_status_tint(actor_state->creature.state_flags, &object->color);
        }

        if (!(actor_state->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(object->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(object);
            }
        } else {
            object->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            actor_state->creature.state_flags &= ~ACTOR_HOVERING;
        }

        actor_state->creature.state_flags &= ~ACTOR_GROUNDED;
        if ((actor_state->creature.state_flags & ~ACTOR_GROUNDED) & ACTOR_HOVERING) {
            if (!(object->flags & SPRITE_UPDATED_THIS_FRAME)) {
                status_flags = actor->action_state_flags;
                if (status_flags & UNIVERN_CLIP_ENDED) {
                    actor->action_state_flags = status_flags & ~UNIVERN_CLIP_ENDED;
                    animation_table = object->frameTable;
                    if (animation_table == univern_alt_direction_frames) {
                        SELECT_VIEW_FRAMES(object, univern_direction_frames, actor_state->creature.facing);
                    }
                    else if (animation_table == univern_direction_frames) {
                        SELECT_VIEW_FRAMES(object, univern_alt_direction_frames, actor_state->creature.facing);
                    }
                }
                if (object->flags & SPRITE_ANIM_DONE) {
                    actor->action_state_flags |= UNIVERN_CLIP_ENDED;
                    if (object->frameTable == univern_direction_frames) {
                        actor->tail.scratch.univern.bob_frame = 0;
                    }
                }
                bob_wave = rsin((actor->tail.scratch.univern.bob_frame << 12) / 21);
                bob = bob_wave >> 8;
                if (actor->action_id == ACTOR_STATE_SPELL) {
                    bob = bob_wave >> 10;
                }
                actor->tail.scratch.univern.bob_frame++;
            }

            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    actor_state->creature.ground_height - HEIGHT_STEP) -
                    actor_state->creature.ground_height;
                if (actor->height_offset.parts.high > ground - 0x30) {
                    actor->height_offset.parts.high -= HOVER_STEP;
                } else if (ground - 0x3A > actor->height_offset.parts.high) {
                    actor->height_offset.parts.high += HOVER_STEP;
                }
            }
        } else {
            movement_flags = actor->action_state_flags;
            actor->tail.scratch.univern.bob_frame = 0;
            actor->action_state_flags = movement_flags & ~UNIVERN_CLIP_ENDED;
            if (!(movement_flags & ACTION_NO_GRAVITY)) {
                ground_offset = (sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    actor_state->creature.ground_height - HEIGHT_STEP)) -
                    actor_state->creature.ground_height;
                if (ground_offset < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = ground_offset;
                    actor->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    actor_state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (!(status_flags & SPRITE_ANIM_PAUSED)) {
            object->flags = status_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        } else {
            object->flags = status_flags & ~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        actor_state->creature.state_flags &= ~ACTOR_GROUNDED;

        if (!((actor_state->creature.state_flags & ~ACTOR_GROUNDED) & ACTOR_HOVERING)) {
            actor->tail.scratch.univern.bob_frame = 0;
            actor->height_offset.parts.high -= bob;
            bob = 0;
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_offset = (sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    actor_state->creature.ground_height - HEIGHT_STEP)) -
                    actor_state->creature.ground_height;
                if (ground_offset < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = ground_offset;
                    actor->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    actor_state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(object->flags & SPRITE_UPDATED_THIS_FRAME)) {
                status_flags = actor->action_state_flags;
                if (status_flags & UNIVERN_CLIP_ENDED) {
                    actor->action_state_flags = status_flags & ~UNIVERN_CLIP_ENDED;
                    animation_table = object->frameTable;
                    if (animation_table == univern_alt_direction_frames) {
                        SELECT_VIEW_FRAMES(object, univern_direction_frames, actor_state->creature.facing);
                    } else if (animation_table == univern_direction_frames) {
                        SELECT_VIEW_FRAMES(object, univern_alt_direction_frames, actor_state->creature.facing);
                    }
                }
                if (object->flags & SPRITE_ANIM_DONE) {
                    actor->action_state_flags |= UNIVERN_CLIP_ENDED;
                    if (object->frameTable == univern_direction_frames) {
                        actor->tail.scratch.univern.bob_frame = 0;
                    }
                }
                bob_wave = rsin((actor->tail.scratch.univern.bob_frame << 12) / 21);
                bob = bob_wave >> 8;
                if (actor->action_id == ACTOR_STATE_SPELL) {
                    bob = bob_wave >> 10;
                }
                actor->tail.scratch.univern.bob_frame++;
            }

            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    actor_state->creature.ground_height - HEIGHT_STEP) -
                    actor_state->creature.ground_height;
                if (actor->height_offset.parts.high > ground - 0x30) {
                    actor->height_offset.parts.high -= HOVER_STEP;
                } else if (ground - 0x3A > actor->height_offset.parts.high) {
                    actor->height_offset.parts.high += HOVER_STEP;
                }
            }
        }

        actor->tail.scratch.univern.bob_frame = 0;
        actor->action_state_flags &= ~UNIVERN_CLIP_ENDED;
    }

    if (actor_state->creature.state_flags & ACTOR_REFRESH_GROUND) {
        actor_state->creature.state_flags = actor_state->creature.state_flags & ~ACTOR_REFRESH_GROUND;
        ground = (sample_terrain_surface_height(tile_center(object->tile_x), tile_center(object->tile_y),
            actor_state->creature.ground_height - HEIGHT_STEP));
        if (ground < TERRAIN_NO_FLOOR) {
            actor->height_offset.parts.high += actor_state->creature.ground_height - ground;
            actor_state->creature.ground_height = ground;
        }
    }
    height = (u16)actor_state->creature.ground_height +
        (u16)actor->height_offset.parts.high;
    height += bob;
    motion->z.w.i = height;
    object->flags |= SPRITE_UPDATED_THIS_FRAME;
}
#include "dungeon/monster/univern.h"

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void dispatch_univern_actions(ActorRecord *body, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 distance;
    u32 flags;
    s8 tile_index;
    u16 action_flags;
    ActorActionHandler resume_handler;
    s16 target_angle;
    ActorRecord *active_actor;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_univern_stored_path(body, context, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, context, sprite, actor);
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
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, context, sprite, univern_reset_direction_frames) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, context, sprite, actor);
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
            if (apply_healing_or_begin_recoil(body, context, sprite, univern_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, context, sprite, actor);
            body->tail.scratch.univern.bob_frame = 0;
            update_univern_parent_motion(body, context, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, context, sprite, actor);
        }
    }

    tile_index = ((s8)find_active_rect_containing_point((u8)(sprite->tile_x), (u8)(sprite->tile_y)));
    sprite->room_index = tile_index;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y)) {
            choose_univern_move(body, context, sprite, actor);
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
            if (resolve_univern_turn_choice(body, context, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                choose_univern_move(body, context, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {

        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_univern_attack(body, context, sprite, actor) != 0) {
                return;
            }
            begin_univern_attack(body, context, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
            active_actor = primary_actor_record;
            actor->creature.facing = target_angle;
            if (active_actor->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(actor);
                return;
            }
            resume_handler = dispatch_univern_actions;
            begin_actor_spell_action(body, context, sprite, univern_spell_start_direction_frames, resume_handler);
            return;

        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            resume_handler = dispatch_univern_actions;

            begin_actor_spell_action(body, context, sprite, univern_spell_start_direction_frames, resume_handler);
            return;

        case TURN_ACTION_UNUSED:
        case TURN_ACTION_SPECIAL_2:
        case TURN_ACTION_MOVE:
        default:
            choose_univern_move(body, context, sprite, actor);
            return;
        }
    }

    flags = actor->creature.state_flags;
    if (flags & ACTOR_PLAYER_SIDE) {
        return;
    }
    if (tile_index >= 0) {
        if (dungeon_rooms[tile_index].flags & ROOM_HOLY_BEAM) {
            return;
        }
    }
    if (flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) {
        return;
    }

    if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) == 0) {
        return;
    }
    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
}
#include "dungeon/monster/univern.h"

/* Advances one stored path step, updates occupied tiles and facing, and sets the movement delay. */
void advance_univern_stored_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *entity, ActorRecord *actor) {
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

    direction_table = entity->frameTable;
    if (direction_table != univern_direction_frames && direction_table != univern_alt_direction_frames) {
        SELECT_VIEW_FRAMES(entity, univern_alt_direction_frames, actor->creature.facing);
        body->tail.scratch.univern.bob_frame = 0;
    }

    old_x = entity->tile_x;
    old_y = entity->tile_y;
    occupancy_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        occupancy_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, occupancy_mask);

    entity->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    entity->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = entity->tile_x;
    new_y = entity->tile_y;
    occupancy_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        occupancy_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, occupancy_mask);

    actor->creature.facing = get_rounded_facing_and_rounding_flag(
        old_x, old_y, entity->tile_x, entity->tile_y,
        &body->action_state_flags);
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;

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

/* Chooses a clear step or attack, records the actor's path, and updates occupied tiles and movement
 * counts. */
void choose_univern_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
    ActorRecord *actor_data) {
    u16 dungeon_flags = g_dungeon_status.flags;
    s16 limit_detour = 0;
    s32 actor_flags;
    s32 trial_angle;
    s32 facing_or_flags;
    s16 turn_index;
    s32 step_offset;
    ActorRecord *blocker;

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor_data->creature.movement_queue_state >= 0) {
        if (actor_data->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_univern_attack(body, position, sprite, actor_data) == 0) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if (g_dungeon_status.active_actor == actor_data) {
            actor_data->creature.action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(dungeon_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor_data, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor_data->creature.state_flags;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            blocker = find_adjacent_actor(actor_data, sprite->tile_x, sprite->tile_y);
            if (blocker != 0) {
                SpriteFrameState *blocker_sprite = NODE_HEADER(blocker)->sprite;
                s16 target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y, blocker_sprite->tile_x, blocker_sprite->tile_y,
                    &body->action_state_flags);
                actor_data->creature.facing = target_angle;
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor_data->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
                actor_data->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
                actor_data->creature.facing +=
                    (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y,
                actor_data->creature.facing) != 0) {
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor_data->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s16 target_angle;
                u16 target_x;
                u16 target_y;
                target_x = reference_tile_object.tile_x +
                    dir_step_x[(actor_data->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];
                target_y = reference_tile_object.tile_y +
                    dir_step_y[(actor_data->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];

                if (sprite->tile_x == target_x &&
                    sprite->tile_y == target_y) {
                    actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    target_x, target_y, &body->action_state_flags);
                actor_data->creature.facing = target_angle;
                if (check_directional_move_and_terrain(target_angle, sprite, actor_data,
                    HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor_data->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &body->action_state_flags);
                }
                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    limit_detour = 1;
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor_data,
                              &body->action_state_flags);
            }
        }
    } else if (sprite->room_index >= 0 &&
               dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM) {
        select_actor_route_target(sprite, body->route_room, actor_data,
                      &body->action_state_flags);
    } else if (!(actor_data->creature.action_flags & ACTOR_ACTION_PENDING)) {
        blocker = probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y,
            actor_data->creature.facing);
        if (blocker != 0 &&
            (blocker->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            get_actor_height_difference(blocker, actor_data) < 0x81) {
            if (check_diagonal_side_height(
                    (actor_data->creature.facing >> DIRECTION_SHIFT) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                        actor_data->creature.ground_height - HEIGHT_STEP) != 0) {
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }

        if (actor_data->creature.state_flags & ACTOR_PLAYER_AWARE) {
            SpriteFrameState *target_position = &reference_tile_object;
            actor_data->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                target_position->tile_x, target_position->tile_y, &body->action_state_flags);
            if (are_tiles_adjacent_no_cross_room_diagonal(
                    sprite->tile_x, sprite->tile_y,
                    target_position->tile_x, target_position->tile_y) != 0) {
                if (get_actor_height_difference(primary_actor_record, actor_data) < 0x81) {
                    if (check_diagonal_side_height(
                            (actor_data->creature.facing >> DIRECTION_SHIFT) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                                actor_data->creature.ground_height - HEIGHT_STEP) != 0) {
                        actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                }
            }
        } else {
            select_actor_route_target(sprite, body->route_room, actor_data,
                          &body->action_state_flags);
        }
    }

    for (turn_index = 0; turn_index < DIRECTION_COUNT; turn_index++) {
        facing_or_flags = actor_data->creature.facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            trial_angle = facing_or_flags - actor_turn_angle_offsets[turn_index];
        } else {
            trial_angle = actor_data->creature.facing + actor_turn_angle_offsets[turn_index];
        }

        if (check_directional_move_and_terrain(trial_angle, sprite, actor_data, HEIGHT_STEP) > MOVE_BLOCKED) {
            short *x_step;

            if (turn_index >= 3 && limit_detour != 0) {
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            actor_data->creature.facing = trial_angle;
            actor_data->creature.path_x[actor_data->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor_data->creature.path_y[actor_data->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor_data->creature.movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                sprite->tile_x, sprite->tile_y,
                (actor_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

            x_step = dir_step_x;
            step_offset = FACING_DIRECTION(actor_data->creature.facing);
            x_step += step_offset;
            sprite->tile_x += *x_step;
            sprite->tile_y += dir_step_y[step_offset];

            set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                (actor_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }

        if (turn_index == 0 &&
            (reference_tile_object.tile_x != sprite->tile_x ||
                reference_tile_object.tile_y != sprite->tile_y)) {
            if (move_actor_after_in_turn_order(actor_data,
                    NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
    }

    if (turn_index >= DIRECTION_COUNT) {
        s32 progress = actor_data->creature.movement_queue_state;
        progress &= PATH_LENGTH_MASK;
        actor_data->creature.movement_queue_state = progress;
        facing_or_flags = actor_data->creature.action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor_data->creature.action_flags = facing_or_flags;
        update_actor_status_and_mp(actor_data);
        return;
    }

    actor_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor_data->creature.pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor_data->creature.pending_turn_updates == 0) {
        actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    turn_index = sample_terrain_surface_height(tile_center(sprite->tile_x),
        tile_center(sprite->tile_y), actor_data->creature.ground_height - HEIGHT_STEP);
    if (turn_index < TERRAIN_NO_FLOOR) {
        actor_data->creature.ground_height = turn_index;
    }
}
#include "dungeon/monster/univern.h"

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorRecord *neighbor;
    u16 status_flags;
    u8 actor_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    actor_flags = actor->creature.movement_queue_state;
    actor_flags &= PATH_LENGTH_MASK;
    actor->creature.movement_queue_state = actor_flags;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return 0;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (status_flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return 0;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = 0;
        body->action_callback.handler = 0;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        SELECT_VIEW_FRAMES(sprite, univern_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
        return 1;
    }
    return -1;
}
#include "dungeon/monster/univern.h"

/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(entity) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(entity) == 0) {
            u8 *facing_frames;

            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite,
                          facing_frames[VIEW_DIRECTION(entity->creature.facing)],
                          0);
            entity->creature.pending_turn_updates--;
            prepare_directional_attack(entity, sprite, entity->creature.facing, 1, 0);
            body->action_state_flags |= ACTION_NO_GRAVITY;
            entity->creature.accuracy = ACCURACY_NORMAL;
            entity->creature.attack_bonus = 0;
        }
    }
}
#include "dungeon/monster/univern.h"

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 resolve_univern_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = choose_creature_action_unless_blocked(position, secondary_context, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_move != 0) {
        choose_univern_move(entity, position, secondary_context, entity);
        result = 0;
        return result;
    }
    switch (state_type) {
    case TURN_CHOICE_WAIT:
        entity->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(entity);
        result = 0;
        return result;
    case TURN_CHOICE_MOVE:
        choose_univern_move(entity, position, secondary_context, entity);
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

/*
 * When the actor reaches its tile, pays the step MP, advances status timers and, if the floor trap check is positive,
 * resumes Univern actions. In TURN_FAST, sets hover height during the move and on resuming.
 */
void finish_univern_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *source, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, source, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(source, actor) > 0) {
            body->action_callback.handler = dispatch_univern_actions;
            /* Univern hovers at -0x30: this height is set on a fast turn only and left again in the next frames. */
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.parts.high = HOVER_HEIGHT;
            }
        }
    } else if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs update_linked_actor_motion and installs dispatch_univern_actions only when
 * it succeeds and the signed floor-trap check returns positive.
 */
void finish_univern_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_univern_actions;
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
void update_univern_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 step_x;
    s32 step_y;
    s32 phase_ticks;
    s32 state;
    s32 dir_offset;
    s32 rise;
    s32 target;
    s32 current;
    ActorRecord *turn_actor;
    u16 flags;
    short *dir_x;
    short *dir_y;

    dir_x = dir_step_x;
    dir_offset = FACING_DIRECTION(actor->creature.facing);
    step_x = dir_x[dir_offset];
    dir_y = dir_step_y;
    step_y = dir_y[dir_offset];
    state = action->action_phase;
    action->action_timer--;

    switch (state) {
    case UNIVERN_ATTACK_BEGIN:
        flags = sprite->flags;
        turn_actor = actor;
        if (flags & SPRITE_OFFSCREEN) {
            action->action_phase = UNIVERN_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(turn_actor, sprite, turn_actor->creature.facing, 1);
            return;
        }
        if (!(flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        SELECT_VIEW_FRAMES(sprite, univern_attack_windup_direction_frames, actor->creature.facing);
        motion->velocity_x.v = (-step_x) << 18;
        motion->velocity_y.v = (-step_y) << 18;
        action->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        action->action_timer = 4;
        motion->velocity_z.v = WORLD_UNITS(-3) / 2;
        action->action_phase++;
        return;

    case UNIVERN_ATTACK_RISE:
        rise = motion->velocity_z.v;
        motion->velocity_z.v = rise + (rise >> 2);
        if (action->action_timer > 0)
            return;
        action->action_timer = 8;
        action->action_phase++;
        return;

    case UNIVERN_ATTACK_HOVER:
        motion->velocity_x.v -= motion->velocity_x.v >> 3;
        motion->velocity_y.v -= motion->velocity_y.v >> 3;
        motion->velocity_z.v -= motion->velocity_z.v >> 3;
        phase_ticks = 4;
        if (action->action_timer == phase_ticks) {
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_z.v = 0;
            SELECT_VIEW_FRAMES(sprite, univern_attack_hover_direction_frames, actor->creature.facing);
        }
        if (action->action_timer > 0)
            return;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        action->action_timer = phase_ticks;
        motion->velocity_x.v = (step_x << 18) + (step_x << 17);
        motion->velocity_y.v = (step_y << 18) + (step_y << 17);
        SELECT_VIEW_FRAMES(sprite, univern_attack_lunge_direction_frames, actor->creature.facing);
        action->action_phase++;
        return;

    case UNIVERN_ATTACK_DIVE:
        action->height_offset.value += 0x80000;
        motion->velocity_x.v += step_x << 18;
        motion->velocity_y.v += step_y << 18;
        if (action->action_timer == 2) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_3);
        }
        turn_actor = actor;
        if (action->action_timer > 0)
            return;
        resolve_attack_damage_and_effects(turn_actor, sprite, turn_actor->creature.facing, 1);

        action->action_phase++;
        return;

    case UNIVERN_ATTACK_LAND:
        action->height_offset.value += 0x80000;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        SELECT_VIEW_FRAMES(sprite, univern_attack_landing_direction_frames, actor->creature.facing);
        motion->velocity_z.v = 0;
        action->height_offset.value = 0;
        action->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        action->action_phase = UNIVERN_ATTACK_RETURN;
        return;

    case UNIVERN_ATTACK_RETURN:
        target = sprite->tile_x << TILE_SHIFT;
        current = motion->x.w.i;
        current -= TILE_SIZE / 2;
        target -= current;
        target <<= 15;
        target >>= 1;
        motion->velocity_x.v = target;
        target = sprite->tile_y << TILE_SHIFT;
        current = motion->y.w.i;
        current -= TILE_SIZE / 2;
        target -= current;
        target <<= 15;
        target >>= 1;
        motion->velocity_y.v = target;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        motion->velocity_x.v = motion->velocity_y.v = 0;
        actor->creature.state_flags |= ACTOR_HOVERING;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        action->action_callback.handler = dispatch_univern_actions;
        g_dungeon_status.active_actor = 0;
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

/* Targets and starts a spell effect, waits for loading and animation, then restores movement and status. */
void advance_univern_spell_action(ActorRecord *body, ObjectPosition *pos, SpriteFrameState *actor, ActorRecord *ent)
{
    ActorAbility *item_slot;
    s32 state_index;
    s16 use_main_link;
    ObjectNodeHeader *actor_parts;
    BlockSpriteBody *sub_actor;
    SpriteFrameState *actor_base;

    use_main_link = 0;
    state_index = body->action_phase;
    actor_parts = body->action_data.nodes[0];
    sub_actor = NODE_BODY(actor_parts);
    actor_base = &sub_actor->entries[0];

    switch (state_index) {
    case ACTOR_WIND_UP_SPELL_CAST:
        if (ent->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (ent->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                use_main_link = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                item_slot = &ent->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                use_main_link = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                item_slot = &ent->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                use_main_link = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                item_slot = &ent->creature.abilities[0];
                break;
            default:
                item_slot = 0;
                break;
            }
        } else {
            s32 slot_type;

            slot_type = ent->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (slot_type) {
            case TURN_ACTION_ABILITY_3:
                item_slot = &ent->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                item_slot = &ent->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                item_slot = &ent->creature.abilities[0];
                break;
            default:
                item_slot = 0;
                break;
            }
        }

        if (item_slot->id != 0) {
            s32 main_link_test;
            u16 state_flags;
            ActorRecord *target_actor;
            SpriteFrameState *target_entity;

            state_flags = body->action_state_flags;
            state_flags &= ~ACTION_SPELL_RELEASED;
            body->action_state_flags = state_flags;
            main_link_test = use_main_link;
            if (main_link_test) {
                ent->creature.target = target_actor = primary_actor_record;
                target_entity = NODE_HEADER(target_actor)->sprite;
                ent->creature.target_tile_x = target_entity->tile_x;
                ent->creature.target_tile_y = target_entity->tile_y;
            } else if (spell_definitions[item_slot->id].aim == SPELL_AIM_TARGET) {
                if ((target_actor = ent->creature.target) != 0) {
                    target_entity = NODE_HEADER(target_actor)->sprite;
                    ent->creature.target_tile_x = target_entity->tile_x;
                    ent->creature.target_tile_y = target_entity->tile_y;
                }
            } else {
                s32 offset_y;
                s32 offset_x;

                ent->creature.target = scan_actor_along_heading(
                    ent, actor->tile_x, actor->tile_y, ent->creature.facing, SPELL_CAST_SCAN_TILES);
                offset_x = __builtin_abs(ent->creature.target_tile_x);
                offset_y = __builtin_abs(ent->creature.target_tile_y);
                ent->creature.target_tile_x = offset_x;
                ent->creature.target_tile_y = offset_y;
            }

            sub_actor->flags &= ~BLOCK_SPRITES_HIDDEN;
            SELECT_VIEW_FRAMES(actor_base, univern_frame_set, ent->creature.facing);
            if (!create_actor_spell_effect(ent, item_slot, use_main_link, &body->action_state_flags)) {
                return;
            }
            actor->flags &= ~SPRITE_ANIM_PAUSED;
            create_scattered_sprite_spawner(pos, 5);
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            body->action_phase++;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            ent->creature.state_flags &= ~ACTOR_GROUNDED;
            ent->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }

        pos->velocity_x.v = pos->velocity_y.v = pos->velocity_z.v = 0;
        set_record_integer_tile_center(pos, actor->tile_x, actor->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(ent);
        ent->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_univern_actions;
        ent->creature.target_tile_x = ent->creature.target_tile_y = 0;
        ent->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_WIND_UP_SPELL_WIND_UP:
        body->height_offset.parts.high += (-0x60 - body->height_offset.parts.high) >> 3;
        if (actor->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(actor, univern_spell_cast_direction_frames, ent->creature.facing);
            body->action_timer = state_index;
            body->action_phase++;
        }
        return;

    case ACTOR_WIND_UP_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            actor->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        actor->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_WIND_UP_SPELL_FINISH:
        body->height_offset.parts.high +=
            (-0x30 - body->height_offset.parts.high) >> 3;
        body->action_timer--;
        if (body->action_timer <= 0 || (actor->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        if ((!(body->action_state_flags & UNIVERN_HOVER_SETTLED) && body->tail.scratch.univern.bob_frame == 2) || (actor->flags & SPRITE_OFFSCREEN)) {
            body->action_state_flags |= UNIVERN_HOVER_SETTLED;
        }
        if (!(actor->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        sub_actor->flags |= BLOCK_SPRITES_HIDDEN;
        pos->velocity_x.v = pos->velocity_y.v = pos->velocity_z.v = 0;
        set_record_integer_tile_center(pos, actor->tile_x, actor->tile_y);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        ent->creature.state_flags |= ACTOR_GROUNDED;
        ent->creature.state_flags |= ACTOR_HOVERING;

        if (actor->frameTable != univern_direction_frames &&
            actor->frameTable != univern_alt_direction_frames) {
            body->tail.scratch.univern.bob_frame = 0;
            body->action_state_flags &= ~UNIVERN_HOVER_SETTLED;
            actor->frameTable = univern_direction_frames;
            select_sprite_entry(
                actor,
                univern_direction_frames[VIEW_DIRECTION(ent->creature.facing)],
                body->tail.scratch.univern.bob_frame);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        if (!(body->action_state_flags & UNIVERN_HOVER_SETTLED)) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_univern_actions;
        advance_status_timers(ent);
        if (ent->creature.pending_turn_updates > 0) {
            ent->creature.pending_turn_updates--;
        }
        ent->creature.target_tile_x = ent->creature.target_tile_y = 0;
        ent->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    default:
        return;
    }
}
#include "dungeon/monster/univern.h"
#include "shared/sprite_frame_state.h"

/* Applies a value change and knockback, then returns the actor to its tile and restores movement. */
void update_univern_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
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

        flight_timer = -1;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            flight_timer = 8;
        }
        body->action_timer = flight_timer;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
        return;

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;

        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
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
        body->action_callback.handler = dispatch_univern_actions;
        return;

    default:
        return;
    }
}
#include "dungeon/monster/univern.h"

/* Moves and fades the defeated actor, awards experience, clears tile occupancy, and unlinks the actor. */
void advance_univern_defeat_removal(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite,
    ActorRecord *entity) {
    s32 direction_offset;
    s32 offset_x;
    s32 offset_y;

    direction_offset = FACING_DIRECTION(entity->creature.movement_facing);
    offset_x = dir_step_x[direction_offset];
    offset_y = dir_step_y[direction_offset];

    switch (action->action_phase) {
    case ACTOR_DEFEAT_WAIT:
        motion->velocity_x.v = offset_x << 16;
        motion->velocity_y.v = offset_y << 16;
        motion->velocity_z.v = WORLD_UNITS(1) / 2;
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        action->action_phase++;
    /* fallthrough */
    case ACTOR_DEFEAT_ANNOUNCE:
    {
        s32 entity_status;
        u32 entity_flags;

        entity_status = entity->creature.property_flags;
        if (entity_status & ACTOR_PARTY_MEMBER) {
            if (!(entity_status & ACTOR_STAND_IN)) {
                announce_familiar_defeat(entity);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);

        action->action_state_flags |= ACTION_NO_GRAVITY;
        entity_flags = entity->creature.state_flags;
        entity_flags &= ~ACTOR_GROUNDED;
        entity_flags &= ~ACTOR_HOVERING;
        entity->creature.state_flags = entity_flags;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->clut = -CLUT_ROWS(2);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        action->action_phase++;
        return;
    }
    case ACTOR_DEFEAT_PLAY_OUT:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        action->action_timer = 0x80;
        action->action_phase++;
        return;
    case ACTOR_DEFEAT_FADE_OUT:
    {
        s32 sound_kind;
        u32 entity_flags;
        u32 sound_x;
        u32 sound_y;
        u8 brightness;

        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        brightness = action->action_timer;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        action->action_timer -= 0x10;
        if (action->action_timer >= 0x10) {
            return;
        }

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);

        entity_flags = entity->creature.state_flags;
        sound_x = sprite->tile_x;
        sound_y = sprite->tile_y;
        sound_kind = TILE_OTHER_SIDE_COUNT_MASK;
        if (entity_flags & ACTOR_PLAYER_SIDE) {
            sound_kind = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(sound_x, sound_y, sound_kind);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
    }
        break;
    }
}
#include "dungeon/monster/univern.h"

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void shrink_hopping_univern(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor)
{
    update_actor_hop_and_shrink(body, motion, position, actor);
}
#include "dungeon/monster/univern.h"

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void advance_univern_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor)
{
    advance_actor_removal(body, motion, position, actor);
}
#include "dungeon/monster/univern.h"

/*
 * Runs update_actor_hop_and_grow and installs dispatch_univern_actions when it
 * returns nonzero.
 */
void finish_univern_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, position, actor)) {
        body->action_callback.handler = dispatch_univern_actions;
    }
}
#include "dungeon/monster/univern.h"

/* Animates status entry and recovery, updates status timers and activity counts, then restores movement. */
void update_sleeping_univern(ActorRecord *body, ObjectPosition *motion_arg, SpriteFrameState *sprite_arg, ActorRecord *entity_arg) {
    ActorRecord *actor = body;
    ObjectPosition *motion = motion_arg;
    SpriteFrameState *sprite = sprite_arg;
    ActorRecord *entity = entity_arg;
    DungeonGlobalStatus *global_state;
    u8 *anim_table;
    u32 clear_mask;
    u32 entity_flags;
    s32 initial_speed;

    switch (actor->action_phase) {
    case UNIVERN_SLEEP_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->height_offset.value = 0;
            SELECT_VIEW_FRAMES(sprite, univern_sleep_direction_frames, entity->creature.facing);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->action_phase = UNIVERN_SLEEP_WAIT;
            return;
        }
        actor->action_state_flags |= ACTION_NO_GRAVITY;
        entity->creature.state_flags &= ~ACTOR_GROUNDED;
        entity->creature.state_flags &= ~ACTOR_HOVERING;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        initial_speed = -0x80000;
        anim_table = univern_rest_direction_frames;
        motion->velocity_z.v = initial_speed;
        SELECT_VIEW_FRAMES(sprite, anim_table, entity->creature.facing);
        actor->action_phase++;
        return;

    case UNIVERN_SLEEP_SINK:
        if (motion->velocity_z.v <= 0xFFFFF) {
            motion->velocity_z.v += WORLD_UNITS(2);
        }
        if (actor->height_offset.value < 0) {
            return;
        }
        actor->height_offset.value = 0;
        motion->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, univern_sleep_direction_frames, entity->creature.facing);
        update_actor_status_and_mp(entity);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->action_phase = UNIVERN_SLEEP_WAIT;
        return;

    case UNIVERN_SLEEP_WAIT:
        actor->action_state_flags &= ~ACTION_NO_GRAVITY;
        entity->creature.state_flags |= ACTOR_GROUNDED;
        if (get_entity_effect_value(&entity->creature, STATUS_SLEEP) == 0) {
            DungeonGlobalStatus *globals;

            SELECT_VIEW_FRAMES(sprite, univern_rest_direction_frames, entity->creature.facing);
            entity_flags = entity->creature.state_flags | ACTOR_HOVERING;
            entity->creature.state_flags = entity_flags;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                clear_mask = ~0x200U;
                break;
            }
            globals = &g_dungeon_status;
            globals->activity_counts.parts.pending_action_count++;
            actor->action_phase++;
            return;
        } else {
            global_state = &g_dungeon_status;
        }

        if (global_state->flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (entity->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, motion, sprite, 0) != 0) {
                return;
            }
        }
        if (entity->creature.mp == 0) {
            if (global_state->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(actor, motion, sprite, entity);
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }
        entity_flags = entity->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, motion, sprite, entity);
            return;
        }
        if (entity_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor, motion, sprite, entity);
            actor->tail.scratch.univern.bob_frame = 0;
            update_univern_parent_motion(actor, motion, sprite, entity);
            return;
        }
        if (entity->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            if (move_actor_after_in_turn_order(
                     entity, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (get_entity_effect_value(&entity->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin = &reference_tile_object;
            s8 coordinate = sprite->room_index;

            if ((((coordinate == origin->room_index) && (coordinate >= 0)) ||
                 (get_tile_chebyshev_distance(origin, sprite) < 2)) &&
                ((generate_random_value() & 7) == 0)) {
                end_actor_status_effects(entity, STATUS_SLEEP);
            }
        }
        if (get_entity_effect_value(&entity->creature, STATUS_SLEEP) != 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, univern_rest_direction_frames, entity->creature.facing);
        entity_flags = entity->creature.state_flags | ACTOR_HOVERING;
        entity->creature.state_flags = entity_flags;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            clear_mask = ~0x200U;
            break;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->action_phase++;
        return;

    case UNIVERN_SLEEP_WAKE:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        } else {
            sprite->frameTable = univern_reset_direction_frames;
        }

        select_sprite_entry(
            sprite, univern_reset_direction_frames[VIEW_DIRECTION(entity->creature.facing)],
            0);

advance_state:
        actor->action_phase++;
        return;

    case UNIVERN_SLEEP_GET_UP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = WORLD_UNITS(-8);
        actor->tail.scratch.univern.bob_frame = 8;
        actor->action_state_flags &= ~UNIVERN_HOVER_SETTLED;
        SELECT_VIEW_FRAMES(sprite, univern_alt_direction_frames, entity->creature.facing);
        actor->action_state_flags |= ACTION_NO_GRAVITY;
        entity->creature.state_flags &= ~ACTOR_GROUNDED;
        actor->action_phase = UNIVERN_SLEEP_END;
        return;

    case UNIVERN_SLEEP_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        actor->action_state_flags &= ~ACTION_NO_GRAVITY;
        entity->creature.state_flags |= ACTOR_GROUNDED;
        actor->action_state_flags |= UNIVERN_HOVER_SETTLED;
        motion->velocity_z.v = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        entity->creature.state_flags &= ~ACTOR_ASLEEP;
        actor->action_callback.handler = dispatch_univern_actions;
        return;
    default:
        return;
    }

    entity->creature.state_flags = clear_mask & entity_flags;
    actor->action_callback.handler = dispatch_univern_actions;

}
#include "dungeon/monster/univern.h"

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_univern_mp_recovery(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity) {
    ObjectPosition *saved_context;
    DungeonGlobalStatus *dungeon_state;
    ActorRecord *saved_entity;
    u8 state;
    s32 direction;

    saved_context = context;
#define context saved_context

    state = action->action_phase;
    saved_entity = entity;
#define entity saved_entity
    switch (state) {
    case ACTOR_REST_BEGIN:
    {
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        sprite->frameTable = univern_rest_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite,univern_rest_direction_frames[direction & DIRECTION_MASK], 0);
        action->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (entity->creature.mp != 0) {
            DungeonGlobalStatus *counter_state;

            sprite->frameTable = univern_reset_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite,univern_reset_direction_frames[direction & DIRECTION_MASK], 0);
            entity->creature.state_flags |= ACTOR_HOVERING;
            counter_state = &g_dungeon_status;
            counter_state->activity_counts.parts.pending_action_count++;
            action->action_phase++;
            return;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if ((entity->creature.hp_delta != 0) &&
            apply_healing_or_begin_recoil(action, context, sprite, 0)) {
            return;
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(action, context, sprite, entity);
            return;
        }

        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(action, context, sprite, entity);
            action->tail.scratch.univern.bob_frame = 0;
            update_univern_parent_motion(action, context, sprite, entity);
            return;
        }

        if (entity->creature.pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            ActorRecord *owner = primary_actor_record;

            if (move_actor_after_in_turn_order(entity,
                    NODE_BODY(owner->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->creature.mp == 0) {
            return;
        }

        sprite->frameTable = univern_reset_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite,univern_reset_direction_frames[direction & DIRECTION_MASK], 0);
        entity->creature.state_flags |= ACTOR_HOVERING;
        dungeon_state->activity_counts.parts.pending_action_count++;

        action->action_phase++;
        return;

    case ACTOR_REST_END:
    {
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        entity->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
        action->action_callback.handler = dispatch_univern_actions;
        return;
    }

    default:
        return;
    }
}
#include "dungeon/monster/univern.h"

/* Follows the carrier while the actor is lifted, swapping its sleep frames back if it is awake and has MP. Once set
 * down, resumes Univern actions if the floor trap check is positive. */
void update_univern_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, motion, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = dispatch_univern_actions;
    } else if (sprite->frameTable == univern_sleep_direction_frames && !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, univern_direction_frames, actor->creature.facing);
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs update_thrown_actor_travel and installs dispatch_univern_actions only when
 * it succeeds and the signed floor-trap check returns positive.
 */
void finish_univern_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_univern_actions;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_univern_actions
 * when it returns nonzero.
 */
void finish_univern_terrain_settle(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, position, actor)) {
        body->action_callback.handler = dispatch_univern_actions;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs update_actor_random_warp and installs dispatch_univern_actions when it
 * returns nonzero.
 */
void update_univern_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, position, actor)) {
        body->action_callback.handler = dispatch_univern_actions;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs update_actor_fade_in and installs dispatch_univern_actions when it returns
 * nonzero.
 */
void finish_univern_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, position)) {
        body->action_callback.handler = dispatch_univern_actions;
    }
}
#include "dungeon/monster/univern.h"

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_univern_actions when it
 * returns positive.
 */
void update_monster_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, position, actor) > 0) {
        body->action_callback.handler = dispatch_univern_actions;
    }
}
#include "dungeon/monster/univern.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/tile_object.h"
#include "dungeon/effect/sprite.h"

/*
 * Runs check_grounded_and_enable_hover and installs dispatch_univern_actions when it
 * returns positive.
 */
void finish_monster_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, motion, position, actor) > 0) {
        body->action_callback.handler = dispatch_univern_actions;
    }
}
