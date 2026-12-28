#include "dungeon/data.h"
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


ActorRecord *(*const dungeon_fa7000_entry)(s16,s16,s16,s16) = spawn_zu;
void (*const dungeon_fa7000_update)(ActorRecord *,ObjectPosition *,SpriteFrameState *) = update_zu_movement;
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/position_views.h"

struct SpriteFrameState;





struct ObjectNodeHeader;

/* Creates Zu at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_zu(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;

    actor = NULL;
    node = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_zu_movement;
        actor->creature.species = MONSTER_ZU;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = zu_default_frames;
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

        initialize_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = update_zu_behavior;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_work.parts.ticks = 0;
        body->height_offset.parts.high = -0x30;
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
void update_zu_movement(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite_arg)
{
    ActorRecord *object = entity;
    ActorActionHandler paused_callback;
    ActorActionHandler update_callback;
    s16 state_or_facing;
    s16 ground_height;
    s32 ground_delta;
    s16 facing;
    s32 bob_offset;
    u16 sprite_flags;

    bob_offset = 0;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        paused_callback = entity->action_callback.handler;
        if (paused_callback == update_zu_behavior) {
            paused_callback(entity, motion, sprite_arg, entity);
            return;
        }
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    state_or_facing = entity->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, sprite_arg, entity) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != 0) {
        update_callback(entity, motion, sprite_arg, entity);
    }
    zu_callbacks[entity->action_id](entity, motion, sprite_arg, entity);
    if (state_or_facing != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite_arg, entity);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (!(entity->creature.state_flags & ACTOR_HOVERING) &&
        !(entity->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    } else {
        entity->fall_ticks = 0;
    }
    entity->height_offset.value += motion->velocity_z.v;
    sprite_flags = sprite_arg->flags;

    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        facing = VIEW_DIRECTION(object->creature.facing);
        state_or_facing = facing;
        if (entity->sprite_direction != state_or_facing) {
            u8 *facing_frames = sprite_arg->frameTable;
            set_sprite_group_frame(sprite_arg,
                facing_frames[state_or_facing],
                sprite_arg->frame_index);
            entity->sprite_direction = facing;
        }

        if (dir_sprite_flag[state_or_facing] != 0) {
            sprite_arg->flags |= SPRITE_FLIP_X;
        } else {
            sprite_arg->flags &= ~SPRITE_FLIP_X;
        }

        if (entity->action_id != ACTOR_STATE_DEFEAT) {
            apply_actor_status_tint(object->creature.state_flags, &sprite_arg->color);
        }

        if (!(object->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite_arg->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite_arg);
            }
        } else {
            sprite_arg->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            object->creature.state_flags &= ~ACTOR_HOVERING;
        }

        object->creature.state_flags &= ~ACTOR_GROUNDED;
        if (object->creature.state_flags & ACTOR_HOVERING) {
            if (!(sprite_arg->flags & SPRITE_UPDATED_THIS_FRAME)) {
                s32 bob_wave = rsin(
                    (entity->action_work.parts.ticks << 12) / 40);
                if (entity->action_id == ACTOR_STATE_SPELL) {
                    bob_offset = bob_wave >> 10;
                } else {
                    bob_offset = bob_wave >> 9;
                }
                entity->action_work.parts.ticks = (entity->action_work.parts.ticks + 1) % 40;
            }

            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    object->creature.ground_height - HEIGHT_STEP) -
                    object->creature.ground_height;
                if (entity->height_offset.parts.high > ground_height - 0x30) {
                    entity->height_offset.parts.high -= HOVER_STEP;
                } else if (ground_height - 0x3A > entity->height_offset.parts.high) {
                    entity->height_offset.parts.high += HOVER_STEP;
                }
            }
        } else {

            entity->action_work.parts.ticks = 0;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {

                ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    object->creature.ground_height - HEIGHT_STEP) - object->creature.ground_height;
                if (entity->height_offset.parts.high > ground_delta) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    object->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            sprite_arg->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite_arg->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        object->creature.state_flags &= ~ACTOR_GROUNDED;

        if (!(object->creature.state_flags & ACTOR_HOVERING)) {
            entity->action_work.parts.ticks = 0;
            entity->height_offset.parts.high -= bob_offset;
            bob_offset = 0;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {

                ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    object->creature.ground_height - HEIGHT_STEP) - object->creature.ground_height;
                if (entity->height_offset.parts.high > ground_delta) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    object->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite_arg->flags & SPRITE_UPDATED_THIS_FRAME)) {
                s32 bob_wave = rsin(
                    (entity->action_work.parts.ticks << 12) / 40);
                if (entity->action_id == ACTOR_STATE_SPELL) {
                    bob_offset = bob_wave >> 10;
                } else {
                    bob_offset = bob_wave >> 9;
                }
                entity->action_work.parts.ticks = (entity->action_work.parts.ticks + 1) % 40;
            }

            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    object->creature.ground_height - HEIGHT_STEP) -
                    object->creature.ground_height;
                if (entity->height_offset.parts.high > ground_height - 0x30) {
                    entity->height_offset.parts.high -= HOVER_STEP;
                } else if (ground_height - 0x3A > entity->height_offset.parts.high) {
                    entity->height_offset.parts.high += HOVER_STEP;
                }
            }
        }

        entity->action_work.parts.ticks = 0;
    }

    if (object->creature.state_flags & ACTOR_REFRESH_GROUND) {
        object->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite_arg->tile_x),
            tile_center(sprite_arg->tile_y),
            object->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            entity->height_offset.parts.high =
                entity->height_offset.parts.high +
                (object->creature.ground_height - ground_height);
            object->creature.ground_height = ground_height;
        }
    }

    motion->z.w.i =
        object->creature.ground_height + entity->height_offset.parts.high + bob_offset;
    sprite_arg->flags |= SPRITE_UPDATED_THIS_FRAME;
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

/* Updates actor behavior, animation, and facing from its status and dungeon state. */
/* Selects Zu's movement, attacks, spells, and turn processing, then maintains its idle frames and facing
 * near the player. */
void update_zu_behavior(ActorRecord *body, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorRecord *stats;
    u16 angle_aux;
    s32 status_flags;
    s8 tile_index;
    u16 action_state;
    u32 dungeon_flags = g_dungeon_status.flags;

    stats = actor;

    if (dungeon_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_zu_path(body, context, sprite, actor);
        return;
    }

    if (stats->creature.mp == 0) {
        begin_actor_out_of_mp(body, context, sprite, stats);
        if (sprite->frameTable == zu_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, zu_action_direction_frames, stats->creature.facing);
        return;
    }

    if (stats->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == zu_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            stats->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, context, sprite, zu_action_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (stats->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, context, sprite, stats);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }

        if (sprite->frameTable != zu_default_frames) {
            body->action_work.parts.ticks = 0;
            sprite->frameTable = zu_default_frames;
            select_sprite_entry(sprite,
                zu_default_frames[VIEW_DIRECTION(stats->creature.facing)],
                body->action_work.parts.ticks);
        }

        stats->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (stats->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, context, sprite, zu_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (stats->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, context, sprite, stats);
            body->action_work.parts.ticks = 0;
            update_zu_parent_motion(body, context, sprite, stats);
            return;
        }

        if (can_entity_gain_level(stats) != 0) {
            apply_pending_actor_level_up(body, context, sprite, stats);
        }
    }

    tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_index;

    if (stats->creature.pending_turn_updates > 0) {
        if (stats->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(stats);
            return;
        }
        if (!((sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y))) {
            action_state = stats->creature.action_flags;
            if (!(action_state & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                    if (move_actor_after_in_turn_order(stats,
                            NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (resolve_zu_turn_choice(body, context, sprite, 0) == 0) {
                    return;
                }
                action_state = stats->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
                stats->creature.action_flags = action_state;
            }

            if (action_state & ACTOR_ACTION_PENDING) {
                switch (stats->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
                case TURN_ACTION_SPECIAL:
                    begin_zu_bark(body, context, sprite, stats);
                    return;

                case TURN_ACTION_ATTACK:
                    if (try_zu_attack(body, context, sprite, stats) != 0) {
                        return;
                    }
                    begin_zu_attack(body, context, sprite, stats);
                    return;

                case TURN_ACTION_WAIT:
                    update_actor_status_and_mp(stats);
                    return;

                case TURN_ACTION_COMBINED_1:
                case TURN_ACTION_COMBINED_2:
                case TURN_ACTION_COMBINED_3:
                {
                    ActorRecord *player;
                    s16 facing_angle;

                    facing_angle = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &angle_aux);
                    player = primary_actor_record;
                    stats->creature.facing = facing_angle;
                    if (player->action_id != ACTOR_STATE_ATTACK) {
                        update_actor_status_and_mp(stats);
                        return;
                    }
                }

                /* fallthrough */
                case TURN_ACTION_ABILITY_1:
                case TURN_ACTION_ABILITY_2:
                case TURN_ACTION_ABILITY_3:
                    begin_actor_spell_action(body, context, sprite, zu_spell_direction_frames, update_zu_behavior);
                    return;

                case TURN_ACTION_UNUSED:
                case TURN_ACTION_SPECIAL_2:
                case TURN_ACTION_MOVE:
                default:
                    break;
                }
            }
        }
        select_zu_movement(body, context, sprite, stats);
        return;
    }

    status_flags = stats->creature.state_flags;
    if (status_flags & ACTOR_PLAYER_SIDE) {
        return;
    }
    if (tile_index >= 0) {
        if (dungeon_rooms[tile_index].flags & ROOM_HOLY_BEAM) {
            return;
        }
    }
    if (status_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) {
        return;
    }

    if (are_tiles_adjacent_no_cross_room_diagonal(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
        stats->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &angle_aux);
    }
}

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status.h"
#include "shared/sprite_frame_state.h"


   /* The movement queue index selects the next stored X and Y path entries. */

/* Advance the entity along its stored path and update its movement state. */
void advance_zu_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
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

    if (sprite->frameTable != zu_default_frames) {
        SELECT_VIEW_FRAMES(sprite, zu_default_frames, actor->creature.facing);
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


/* Selects a movement direction and updates the actor's position and movement state.
 * body: the movement record (action_state_flags holds the turn flags, route_room the room the actor routes toward);
 * sprite: its tile is the grid cell the actor stands on; actor_data: the actor. */
void select_zu_movement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    u16 dungeon_flags = g_dungeon_status.flags;
    s32 limit_detour = 0;
    s16 detour_check;
    s32 actor_flags;
    s32 trial_angle;
    s32 facing_or_flags;
    u16 turn_flags;
    s16 turn_index;
    s16 *turn_table;
    s32 step_offset;
    ActorRecord *blocker;

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor_data->creature.movement_queue_state >= 0) {
        if (actor_data->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_zu_attack(body, position, sprite, actor_data) == 0) {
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
                SpriteFrameState *blocker_owner = NODE_HEADER(blocker)->sprite;
                s16 target_angle = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    blocker_owner->tile_x, blocker_owner->tile_y,
                    &body->action_state_flags);
                actor_data->creature.facing = target_angle;
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor_data->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
                actor_data->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
                actor_data->creature.facing += (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y, actor_data->creature.facing) != 0) {
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor_data->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s16 target_angle;
                s32 target_x;
                s32 target_y;
                u16 *turn_data;
                target_x = reference_tile_object.tile_x +
                    (u16)dir_step_x[(actor_data->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];
                target_y = reference_tile_object.tile_y +
                    (u16)dir_step_y[(actor_data->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];

                if (sprite->tile_x == (u16)target_x &&
                    sprite->tile_y == (u16)target_y) {
                    actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                turn_data = &body->action_state_flags;
                target_angle = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    target_x, target_y, turn_data);
                actor_data->creature.facing = target_angle;
                if (check_directional_move_and_terrain(target_angle, sprite, actor_data, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor_data->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, turn_data);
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
        blocker = probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y, actor_data->creature.facing);
        if (blocker != 0 &&
            (blocker->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            get_actor_height_difference(blocker, actor_data) < 0x81) {
            if (check_diagonal_side_height(
                    (actor_data->creature.facing >> DIRECTION_SHIFT) & 0xFFFF,
                    sprite->tile_x, sprite->tile_y,
                    actor_data->creature.ground_height - HEIGHT_STEP) != 0) {
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }

        if (actor_data->creature.state_flags & ACTOR_PLAYER_AWARE) {
            SpriteFrameState *target_position = &reference_tile_object;
            actor_data->creature.facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                target_position->tile_x, target_position->tile_y, &body->action_state_flags);
            if (are_tiles_adjacent_no_cross_room_diagonal(
                    sprite->tile_x, sprite->tile_y,
                    target_position->tile_x, target_position->tile_y) != 0) {
                if (get_actor_height_difference(primary_actor_record, actor_data) < 0x81) {
                    if (check_diagonal_side_height(
                            (actor_data->creature.facing >> DIRECTION_SHIFT) & 0xFFFF,
                            sprite->tile_x,
                                sprite->tile_y,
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

    turn_index = 0;
    turn_table = actor_turn_angle_offsets;

    for (; turn_index < DIRECTION_COUNT; turn_index++) {
        turn_flags = body->action_state_flags;
        facing_or_flags = actor_data->creature.facing;
        if (turn_flags & ACTION_FACING_ROUNDED_UP) {
            trial_angle = facing_or_flags - turn_table[turn_index];
        } else {
            trial_angle = facing_or_flags + turn_table[turn_index];
        }

        if (check_directional_move_and_terrain(trial_angle, sprite, actor_data, HEIGHT_STEP) > MOVE_BLOCKED) {
            short *x_step;

            if (turn_index >= 3) {
                detour_check = limit_detour;
                if (detour_check != 0) {
                    actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }

            actor_data->creature.facing = trial_angle;
            /* remember the cell in the actor's trail of visited cells */
            actor_data->creature.path_x[actor_data->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_x;
            actor_data->creature.path_y[actor_data->creature.movement_queue_state & PATH_LENGTH_MASK] = sprite->tile_y;
            actor_data->creature.movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                sprite->tile_x, sprite->tile_y,
                (actor_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

            x_step = dir_step_x;
            step_offset = FACING_DIRECTION(actor_data->creature.facing);
            x_step += step_offset;
            sprite->tile_x += *x_step;
            sprite->tile_y += dir_step_y[step_offset];

            set_tile_flags_or_count_occupant(
                sprite->tile_x, sprite->tile_y,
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

    turn_index = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
        actor_data->creature.ground_height - HEIGHT_STEP);
    if (turn_index < TERRAIN_NO_FLOOR) {
        actor_data->creature.ground_height = turn_index;
    }
}

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Checks whether the actor can transition and starts its directional effect. */
s16 try_zu_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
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
        SELECT_VIEW_FRAMES(sprite, zu_default_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
        return 1;
    }
    return -1;
}

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Starts Zu's attack in the current frames with gravity off, once it gets the action slot; a pending turn is used
 * up. */
void begin_zu_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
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

#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/player/object/action_state.h"
/* Update entity state and flags according to the state query result. */
/* Relinks Zu's state, updates movement or status as needed, and returns 1 only when dungeon activity
 * allows a new action. */
s16 resolve_zu_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = choose_creature_action_unless_blocked(position, secondary_context, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_move != 0) {
        select_zu_movement(entity, position, secondary_context, entity);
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
        select_zu_movement(entity, position, secondary_context, entity);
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



/* Select the bank actor callback when the resident checks succeed. */
void finish_zu_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *source, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, source, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(source, actor) > 0) {
            body->action_callback.handler = update_zu_behavior;
            /* Zu hovers at -0x30: this height is set on a fast turn only and left again in the next frames. */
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


/* Select the bank actor callback when the resident checks succeed. */
void update_pushed_monster(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_zu_behavior;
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

/* Updates a staged movement action, spawns particles, and restores the actor when finished. */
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
void update_zu_windup_strike(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_x;
    s32 direction_y;
    s32 setup_value;
    s32 velocity;
    s32 actor_flags;
    s32 velocity_y;
    s32 direction_index;
    s32 delta_x;
    s32 delta_z;
    s32 random_value;
    void *texture_word;
    s32 velocity_x;
    s32 velocity_z;
    s32 operand;
    s32 sprite_flags;
    s32 operand_3;
    s32 current_y;
    s32 index;
    s32 state;
    BankEffectFadeBody *particle_motion;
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
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
            return;
        }
        setup_value = ~ACTOR_GROUNDED;
        operand = ~ACTOR_HOVERING;
        velocity = -direction_x;
        velocity <<= 18;
        motion->velocity_x.v = velocity;
        velocity = -direction_y;
        velocity <<= 18;
        motion->velocity_y.v = velocity;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor_flags = actor->creature.state_flags;
        actor_flags &= setup_value;
        actor_flags &= operand;
        actor->creature.state_flags = actor_flags;
        body->action_timer = 4;
        motion->velocity_z.v = WORLD_UNITS(-3);
        body->action_phase++;
        return;

    case ZU_ATTACK_RISE:
        velocity_y = motion->velocity_z.v;
        motion->velocity_z.v = velocity_y + (velocity_y >> 2);
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 8; body->action_phase++;
        return;

    case ZU_ATTACK_AIM:
        velocity_x = motion->velocity_x.v;
        operand_3 = motion->velocity_y.v;
        motion->velocity_x.v = velocity_x - (velocity_x >> 3);
        velocity_z = motion->velocity_z.v;
        motion->velocity_y.v = operand_3 - (operand_3 >> 3);
        motion->velocity_z.v = velocity_z - (velocity_z >> 3);
        if ((body->action_timer == 4) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_z.v = 0;
            sprite->frameTable = zu_attack_direction_frames;
            direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, zu_attack_direction_frames[direction_index & DIRECTION_MASK], 0);
        }
        if (body->action_timer > 0) {
            return;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_timer = 4;
        motion->velocity_x.v = (direction_x << 18) + (direction_x << 17);
        motion->velocity_y.v = (direction_y << 18) + (direction_y << 17);
        play_sound_if_enabled(AUDIO_MONSTER_LUNGE);
        body->action_phase++;
        return;

    case ZU_ATTACK_DIVE:
        body->height_offset.value += 0x80000;
        motion->velocity_x.v += direction_x << 18;
        motion->velocity_y.v += direction_y << 18;
        if (body->action_timer > 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);

        body->action_phase++;
        return;

    case ZU_ATTACK_RECOVER:
        body->height_offset.value += 0x80000;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_HOVERING;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_timer = state;
        body->action_phase = ZU_ATTACK_RETURN;
        return;

    case ZU_ATTACK_RETURN:
        delta_x = sprite->tile_x << TILE_SHIFT;
        operand = motion->x.w.i - TILE_SIZE / 2;
        delta_x -= operand;
        delta_x = (delta_x << 15) >> 1;
        motion->velocity_x.v = delta_x;
        delta_z = sprite->tile_y << TILE_SHIFT;
        current_y = motion->y.w.i - TILE_SIZE / 2;
        delta_z -= current_y;
        motion->velocity_y.v = (delta_z << 15) >> 1;
        if (!(sprite->flags & SPRITE_OFFSCREEN) &&
            (body->action_timer != 0)) {
            for (index = 9; index >= 0; index--) {
                particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    register_node(particle, project_sprite_chain);
                    particle_motion = NODE_BODY(particle);
                    particle->update_callback = update_zu_effect_fade;
                    particle_sprite = particle->sprite;
                    particle_motion->origin.vx =
                        motion->x.w.i - (direction_x * 0x28);
                    particle_motion->origin.vy =
                        motion->y.w.i - (direction_y * 0x28);
                    particle_motion->origin.vz = motion->z.w.i;
                    particle_motion->offset.vx = rand() & 0xF;
                    particle_motion->offset.vy = 0;
                    particle_motion->offset.vz = (rand() & 0xF) + 8;
                    random_value = rand();
                    setup_value = 0x00C0C0C0;
                    particle_motion->rotation.vx = random_value;
                    operand = (u16)actor->creature.facing;
                    particle_motion->countdown = 5;
                    particle_motion->rotation.vz = operand;
                    sprite_flags = particle_sprite->flags;
                    particle_sprite->scale_x = particle_sprite->scale_y = ONE;
                    particle_sprite->tpage_abr = BLEND_ADD_QUARTER;
                    particle_sprite->frame_entry = directional_effect_entries;
                    particle_sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    texture_word = directional_effect_entries->source;
                    particle_sprite->frame_index = 0;
                    particle_sprite->frame_ticks = 0;
                    particle_sprite->color.word = setup_value;
                    particle_sprite->source = texture_word;
                }
            }
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x,
                      sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_zu_behavior;
        g_dungeon_status.active_actor = 0;
        sprite->frameTable = zu_default_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, zu_default_frames[direction_index & DIRECTION_MASK], 0);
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

/* Updates the selected action's targeting, motion, and completion state. */
/* Starts a targeted Zu spell and source effect, eases its vertical offset toward -48, then restores idle
 * and status. */
void update_zu_spell_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *actor_input, ActorRecord *actor) {
    s16 special;
    ActorAbility *ability;
    s32 state;
    s32 slot_kind;
    s32 special_copy;
    ActorRecord *target;
    SpriteFrameState *target_record;
    s32 abs_x;
    s32 abs_y;
    s32 item_id;

    state = body->action_phase;
    special = 0;
    switch (state) {
    case ACTOR_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            slot_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (slot_kind) {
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
                ability = 0;
                break;
            }
        }

        if (ability->id != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            special_copy = special;
            if (special_copy) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_record = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_record->tile_x;
                actor->creature.target_tile_y = target_record->tile_y;
            } else {
                item_id = ability->id;
                if (spell_definitions[item_id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != 0) {
                        target_record = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_record->tile_x;
                        actor->creature.target_tile_y = target_record->tile_y;
                    }
                } else {
                    actor->creature.target = scan_actor_along_heading(
                        actor, actor_input->tile_x, actor_input->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);

                    abs_x = abs(actor->creature.target_tile_x);
                    abs_y = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = abs_x;
                    actor->creature.target_tile_y = abs_y;
                }
            }

            if (create_actor_spell_effect(actor, ability, special,
                              &body->action_state_flags) == 0) {
                return;
            }
            actor_input->flags &= ~SPRITE_ANIM_PAUSED;
            create_scattered_sprite_spawner(motion, 4);
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            body->action_timer = 4;
            body->action_phase++;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, actor_input->tile_x, actor_input->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_zu_behavior;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            actor_input->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        actor_input->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
                        /* fall through */

    case ACTOR_SPELL_FINISH:
        body->height_offset.parts.high +=
            (-0x30 - body->height_offset.parts.high) >> 3;
        body->action_timer--;
        if (body->action_timer > 0) {
            if ((actor_input->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
                return;
            }
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if ((actor_input->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, actor_input->tile_x, actor_input->tile_y);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        actor->creature.state_flags |= ACTOR_HOVERING;

        if (actor_input->frameTable != zu_default_frames) {
            actor_input->frameTable = zu_default_frames;
            select_sprite_entry(actor_input,
                          zu_default_frames[VIEW_DIRECTION(actor->creature.facing)],
                          body->action_work.parts.ticks);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor_input->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = update_zu_behavior;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates > 0) {
            actor->creature.pending_turn_updates--;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        break;
    default:
        return;
    }
}

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"

/* Updates staged directional motion, then restores the entity to its tile and animation. */
void update_zu_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 timer_signed;
    s32 direction;
    ObjectNodeHeader *owner_node;
    s32 state;
    s32 timer_wide;
    u32 entity_flags;
    u16 action_flags;

    state = body->action_phase;
    direction = FACING_DIRECTION(entity->creature.movement_facing);

    switch (state) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(entity);
        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            motion->velocity_z.v = WORLD_UNITS(-3);
            begin_actor_defeat_with_frames(body, motion, sprite, zu_hurt_direction_frames);
            return;
        }

        motion->velocity_x.v =
            dir_step_x[direction] << 18;
        motion->velocity_y.v =
            dir_step_y[direction] << 18;
        motion->velocity_z.v = WORLD_UNITS(2);

        action_flags = body->action_state_flags;
        action_flags |= ACTION_NO_GRAVITY;
        body->action_state_flags = action_flags;
        entity_flags = entity->creature.state_flags;
        entity_flags &= ~ACTOR_GROUNDED;
        entity_flags &= ~ACTOR_HOVERING;
        entity->creature.state_flags = entity_flags;

        body->action_phase++;
        timer_signed = -1;
        if (entity->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer_signed = 8;
        }
        body->action_timer = timer_signed;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
        return;
    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -=
            dir_step_x[direction] << 15;
        motion->velocity_y.v -= dir_step_y[direction] << 15;

        timer_signed = body->action_timer;
        timer_wide = (u16)body->action_timer;
        if (timer_signed > 0) {
            body->action_timer = timer_wide - 1;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }

        if (body->action_timer != 0) {
            return;
        }
        if (entity->creature.hp == 0) {
            body->action_phase = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            motion->velocity_z.v = WORLD_UNITS(-3);
            begin_actor_defeat_with_frames(body, motion, sprite, zu_hurt_direction_frames);
        } else {
            body->action_timer = 5;
            body->action_phase++;
        }
        return;
    case ACTOR_RECOIL_SETTLE:
        motion->velocity_z.v = WORLD_UNITS(-3);
        if (body->action_timer != 0) {
            s32 tile_coord;
            s32 position_offset;

            tile_coord = sprite->tile_x << TILE_SHIFT;
            position_offset = motion->x.w.i;
            position_offset -= TILE_SIZE / 2;
            motion->velocity_x.v = (tile_coord - position_offset) << 15;
            tile_coord = sprite->tile_y << TILE_SHIFT;
            position_offset = motion->y.w.i;
            position_offset -= TILE_SIZE / 2;
            motion->velocity_y.v = (tile_coord - position_offset) << 15;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        entity->creature.state_flags |= ACTOR_GROUNDED;
        entity->creature.state_flags |= ACTOR_HOVERING;
        SELECT_VIEW_FRAMES(sprite, zu_default_frames, entity->creature.facing);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_zu_behavior;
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
void update_zu_defeat_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        sprite->clut -= CLUT_ROWS(2);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_PLAY_OUT:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        body->action_timer = 0x80;
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_FADE_OUT:
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = body->action_timer;
        body->action_timer -= 0x10;
        if (body->action_timer >= 0x10) {
            return;
        }
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(actor);
        detach_record_and_update_slot_state(actor);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
            (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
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


/* Forward all four bank callback arguments to the resident handler. */
void update_zu_hop_and_shrink(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, source, actor);
}

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



/* Forward all four bank callback arguments to the resident handler. */
void forward_actor_removal_callback(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *actor) {
    advance_actor_removal(body, position, source, actor);
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Restore the bank actor callback after the resident state check succeeds. */
void update_monster_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, source, actor) != 0) {
        body->action_callback.handler = update_zu_behavior;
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
void update_sleeping_zu(ActorRecord *controller, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 actor_flags;

    switch (controller->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, zu_sleep_direction_frames, actor->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        controller->action_phase++;
        return;
    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, zu_wake_direction_frames, actor->creature.facing);
            actor_flags = actor->creature.state_flags | ACTOR_HOVERING;
            actor->creature.state_flags = actor_flags;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags = actor_flags & ~ACTOR_ASLEEP;
                controller->action_callback.handler = update_zu_behavior;
            } else {
                controller->action_timer = 3;

                g_dungeon_status.activity_counts.parts.pending_action_count++;
                controller->action_phase++;
            }
            return;
        }
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(controller, motion, sprite, 0) != 0) {
                return;
            }
        }
        if (actor->creature.mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(controller, motion, sprite, actor);
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(controller, motion, sprite, actor);
            return;
        }
        if (actor_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(controller, motion, sprite, actor);
            controller->action_work.parts.ticks = 0;
            update_zu_parent_motion(controller, motion, sprite, actor);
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
            s8 tile = sprite->room_index;

            if (((tile == origin->room_index) && (tile >= 0)) ||
                (get_tile_chebyshev_distance(origin, sprite) < 2)) {
                if (!(generate_random_value() & 7)) {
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
            controller->action_callback.handler = update_zu_behavior;
        } else {
            controller->action_timer = 3;

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            controller->action_phase++;
        }
        return;
    case ACTOR_REST_END:
        controller->action_timer--;
        if (controller->action_timer <= 0) {
            motion->velocity_z.v = WORLD_UNITS(-16);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        controller->action_work.parts.ticks = 0;
        SELECT_VIEW_FRAMES(sprite, zu_default_frames, actor->creature.facing);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        controller->action_callback.handler = update_zu_behavior;
    }
}

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/position_views.h"


/* Advances entity animation states and updates the shared activity count. */
void wait_zu_mp_recovery(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity) {
    ObjectPosition *saved_context;
    DungeonGlobalStatus *dungeon_state;
    ActorRecord *saved_entity;
    u8 state;
    s32 direction;

    saved_context = context;
#define context saved_context

    state = controller->action_phase;
    saved_entity = entity;
#define entity saved_entity
    switch (state) {
    case ACTOR_REST_BEGIN:
    {
        DungeonGlobalStatus *activity_counts;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        activity_counts = &g_dungeon_status;
        activity_counts->activity_counts.parts.pending_action_count--;
        sprite->frameTable = zu_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, zu_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        controller->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (entity->creature.mp != 0) {
            DungeonGlobalStatus *activity_counts;

            sprite->frameTable = zu_action_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, zu_action_direction_frames[direction & DIRECTION_MASK], 0);
            entity->creature.state_flags |= ACTOR_HOVERING;
            activity_counts = &g_dungeon_status;
            activity_counts->activity_counts.parts.pending_action_count++;
            controller->action_phase++;
            return;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if ((entity->creature.hp_delta != 0) &&
            apply_healing_or_begin_recoil(controller, context, sprite, 0)) {
            return;
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(controller, context, sprite, entity);
            return;
        }

        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(controller, context, sprite, entity);
            controller->action_work.parts.ticks = 0;
            update_zu_parent_motion(controller, context, sprite, entity);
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

        sprite->frameTable = zu_action_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, zu_action_direction_frames[direction & DIRECTION_MASK], 0);
        entity->creature.state_flags |= ACTOR_HOVERING;
        dungeon_state->activity_counts.parts.pending_action_count++;

        controller->action_phase++;
        return;

    case ACTOR_REST_END:
    {
        DungeonGlobalStatus *activity_counts;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        activity_counts = &g_dungeon_status;
        activity_counts->activity_counts.parts.pending_action_count--;
        entity->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
        controller->action_callback.handler = update_zu_behavior;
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



/* Update actor and sprite state after checking the target entity. */
void update_zu_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_zu_behavior;
            return;
        }
    } else if (sprite->frameTable == zu_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, zu_default_frames, actor->creature.facing);
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Select the bank actor callback when the resident checks succeed. */
void update_thrown_monster(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_zu_behavior;
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Interpolate the actor toward its terrain tile; once the move finishes, return control to update_zu_behavior. */
void settle_monster_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, source, actor) != 0) {
        body->action_callback.handler = update_zu_behavior;
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Run the spinning fall; once it finishes, return control to update_zu_behavior. */
void update_monster_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *actor) {
    if (update_actor_random_warp(body, position, source, actor) != 0) {
        body->action_callback.handler = update_zu_behavior;
    }
}

#include "dungeon/monster/zu.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Restore the bank actor callback after the resident state check succeeds. */
void update_monster_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *unused_actor) {
    if (update_actor_fade_in(body, position, source) != 0) {
        body->action_callback.handler = update_zu_behavior;
    }
}

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"



/* Updates the effect's motion and fade, then marks it for removal. */
void update_zu_effect_fade(BankEffectFadeBody *effect, ObjectPosition *position, SpriteFrameState *visual)
{
    VertexTransformRequest transform;
    SVECTOR transformed_pos;
    s32 quarter_angle;
    u16 angle;
    s32 height_jitter;
    s32 height;

    switch (effect->phase) {
    case 0:
        advance_sprite_animation_and_textures(visual);
        if (visual->flags & SPRITE_ANIM_DONE) {
            visual->frame_index = 0;
            visual->frame_ticks = 0;
        }
        visual->color.word += 0xFFE7E7E8;
        if ((u8)visual->color.word < 0x30U) {
            effect->phase++;
        }

        angle = effect->offset.vz + 10;
        quarter_angle = (angle << 16) >> 18;
        effect->offset.vz = angle;
        effect->offset.vx = -(quarter_angle * quarter_angle) >> 4;

        height_jitter = rand() & 0x7F;

        /* BYTES: A signed read changes the compiled angle update. */
        height = (u16)effect->rotation.vx;
        height += 0x140;
        height += height_jitter;
        effect->rotation.vx = height;
        effect->offset.vx += effect->countdown >> 1;
        if (effect->countdown & 1) {
            effect->offset.vz++;
        }

        transform.source = &effect->offset;
        transform.destination = &transformed_pos;
        transform.rotation = effect->rotation;
        transform.translation = effect->origin;
        transform.count = 1;
        transform.rotation_mode = 1;
        transform_rotated_vertices(&transform);
        position->x.w.i = transformed_pos.vx;
        position->y.w.i = transformed_pos.vy;
        position->z.w.i = transformed_pos.vz;
        effect->countdown--;
        break;
    case 1:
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
void begin_zu_bark(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part_b, ActorRecord *actor) {
    s32 flags;
    void *call_arg;
    void *pass_result;
    void *raw_result;
    ActorRecord *field_60;
    u8 *table_base;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = 0;
        body->action_id = ZU_STATE_BARK;
        body->action_phase = 0;
        if (actor->creature.state_flags & ACTOR_CONFUSED) {
            flags = actor->creature.property_flags;
            if (!(flags & ACTOR_CONFUSION_ROLLED)) {
                flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.property_flags = flags;
                actor->creature.facing = (actor->creature.facing + ((generate_random_value() & 7) << 9));
            }
        }
        field_60 = probe_directional_neighbor(actor, part_b->tile_x, part_b->tile_y,
            actor->creature.facing);
        table_base = zu_bark_direction_frames;
        actor->creature.target = field_60;
        SELECT_VIEW_FRAMES(part_b, table_base, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        raw_result = get_unused_text_buffer();
        call_arg = actor;
        pass_result = raw_result;
        raw_result = append_entity_display_text(call_arg, pass_result);
        clear_byte_and_advance(expand_text_control_codes(zu_action_message_suffix, raw_result));
        display_text_with_fullwidth_adjustment(pass_result);
    }
}

#include "common.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"


#include "dungeon/actor/timed_visual_scale_steps.h"

const ParameterRecord5 zu_bark_scale_x_steps = {{4096,3072,4096,6144,5120}};
const ParameterRecord5 zu_bark_scale_y_steps = {{4096,6144,4096,2048,3072}};

/* Zu barks at its target: a familiar not set to stand moves to the next AI mode, others may be paralysed; a
 * bark-proof talent stops it. Spends MP (base 8). */
void update_zu_bark(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation_input, ActorRecord *actor) {
    SVECTOR spawn_offset;
    Record10 effect_values_1c = zu_bark_scale_x_steps.scale_steps;
    Record10 effect_values_1e = zu_bark_scale_y_steps.scale_steps;
    u16 animation_flags;
    s16 timer;
    ObjectNodeHeader *effect_object;
    CylindricalEffectWork *spawned_data;
    ActorRecord *effect_data;

    body->action_work.parts.ticks--;

    switch (body->action_phase) {
    case ZU_BARK_BEGIN:
        animation_flags = animation_input->flags;
        if (animation_flags & SPRITE_OFFSCREEN) {
            effect_data = actor->creature.target;
            if (effect_data != 0) {
                apply_bark_to_actor(effect_data, 0x10, 0x10);
                body->action_phase = ZU_BARK_FINISH;
            } else {
                body->action_phase = ZU_BARK_FINISH;
            }
            return;
        }

        if (!(animation_flags & SPRITE_ANIM_DONE)) {
            return;
        }

        if (get_sprite_attachment_offset(animation_input->source, animation_input, &spawn_offset, 0) == 0) {
            spawn_offset.vx = spawn_offset.vy = spawn_offset.vz = 0;
        }

        effect_object = allocate_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect_object != NULL) {
            register_node(effect_object, zu_object_callback);
            effect_object->update_callback = update_blinking_light_beam;
            /* This callback consumes the work body allocated by the same node. */
            spawned_data = NODE_BODY(effect_object);
            spawned_data->origin.vx = motion->x.w.i + spawn_offset.vx;
            spawned_data->origin.vy = motion->y.w.i + spawn_offset.vy;
            spawned_data->origin.vz = motion->z.w.i + spawn_offset.vz;
            spawned_data->shade = 0x80;
            spawned_data->timer = 1;
        }
        play_sound_if_enabled(0x815);

        body->action_timer = 0x1E; body->action_phase++;
        return;
    case ZU_BARK_HOLD:
        effect_data = actor->creature.target;
        if (effect_data != 0) {
            timer = body->action_timer;
            if (timer >= 0x12) {
                effect_object = NODE_HEADER(actor->creature.target);
                if (timer < 0x17) {
                    effect_object->sprite->scale_x = effect_values_1c.scales[timer - 0x12];
                    effect_object->sprite->scale_y = effect_values_1e.scales[body->action_timer
                        - 0x12];
                }
            }
        }

        if (body->action_timer == 0x14) {
            effect_data = actor->creature.target;
            if (effect_data != 0) {
                apply_bark_to_actor(effect_data, 0x10, 0x10);
            }
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        SELECT_VIEW_FRAMES(animation_input, zu_bark_wait_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case ZU_BARK_FINISH:
        if (animation_input->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            motion->velocity_x.v = motion->velocity_y.v = 0;
            spend_actor_mp(actor, MP_POINTS(8));
            SELECT_VIEW_FRAMES(animation_input, zu_bark_return_direction_frames, actor->creature.facing);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            body->action_callback.handler = update_zu_behavior;
        }
        break;
    }
}

#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
struct SpriteFrameState;

/* Switches the light beam on and off by a timer, waits longer after stage 7 and removes it at stage 15. */
void update_blinking_light_beam(CylindricalEffectWork *state) {
    u16 next_delay;

    if (state->stage == 8) {
        state->shade += 8;
    }
    state->timer--;
    if (state->timer <= 0) {
        next_delay = 1;
        if (state->stage == 7) {
            next_delay = 0xA;
        }
        state->timer = next_delay;
        state->shade = (state->shade == 0) << 7;
        state->stage++;
    }
    if (state->stage == 0xF) {
        NODE_MARK_REMOVE(state);
    }
}
