#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "shared/audio_commands.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/entity/effect_slots.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Clown actor spawning, action updates, movement, and transition effects. */
#include "dungeon/actor/motion.h"
#include "dungeon/monster/clown.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/clown.h"
#include "engine/cd.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "slus.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "shared/disc_layout.h"
#include "dungeon/level/tile.h"

ActorRecord *(*const resource16_slot0_entry0)(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_clown;

/* Creates Clown at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_clown(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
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
        node->update_callback = update_clown_actor;
        actor->creature.species = MONSTER_CLOWN;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = clown_direction_frames;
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
                    sprite->frameTable = clown_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = dispatch_clown_actions;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}

/* Runs actor callbacks and updates facing, animation, bobbing height, movement, and terrain contact. */
void update_clown_actor(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *state = entity;
    s16 previous_state;
    s32 view_dir;
    u8 dir_index;
    s16 height_offset;
    u16 height_bits;
    s32 hover_limit;
    s16 ground_delta;
    s16 ground_height;
    u16 part_flags;
    s32 entity_flags;
    ActorActionHandler gated_callback;
    ActorActionHandler update_callback;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        gated_callback = entity->action_callback.handler;
        if (gated_callback == dispatch_clown_actions) {
            gated_callback(entity, motion, sprite, entity);
        } else {
            entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    previous_state = entity->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, sprite, entity) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != 0) {
        update_callback(entity, motion, sprite, entity);
    }
    clown_callbacks[entity->action_id](entity, motion, sprite, entity);
    if (previous_state != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite, entity);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (!(entity->creature.state_flags & ACTOR_HOVERING) && !(entity->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    } else {
        entity->fall_ticks = 0;
    }
    entity->height_offset.value += motion->velocity_z.v;

    part_flags = sprite->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        view_dir = VIEW_DIRECTION(state->creature.facing);
        dir_index = view_dir;
        if (entity->sprite_direction != dir_index) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite, facing_frames[dir_index], sprite->frame_index);
            entity->sprite_direction = view_dir;
        }
        if (dir_sprite_flag[dir_index] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        apply_actor_status_tint(state->creature.state_flags, &sprite->color);
        if (!(state->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            state->creature.state_flags &= ~ACTOR_HOVERING;
        }

        entity_flags = state->creature.state_flags;
        entity_flags &= ~ACTOR_GROUNDED;
        state->creature.state_flags = entity_flags;
        entity_flags &= ACTOR_HOVERING;
        if (entity_flags != 0) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                if (sprite->frameTable == clown_direction_frames) {
                    u16 bob_tick = entity->action_count++;
                    entity->action_work.height += rsin((s16)bob_tick * 0xAA) << 5;
                }
            }
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, state->creature.ground_height - HEIGHT_STEP);
                hover_limit = HOVER_HEIGHT;
                height_offset = entity->height_offset.parts.high;
                height_bits = entity->height_offset.parts.high;
                if (height_offset > hover_limit) {
                    entity->height_offset.parts.high = height_bits - HOVER_STEP;
                } else if (height_offset < HOVER_HEIGHT - HOVER_BAND) {
                    entity->height_offset.parts.high = height_bits + HOVER_STEP;
                }
            }
        } else {
            s32 bob_offset = entity->action_work.height;
            entity->action_count = 0;
            entity->action_work.height = 0;
            entity->height_offset.value -= bob_offset;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    state->creature.ground_height - HEIGHT_STEP) -
                        state->creature.ground_height;
                if (ground_delta < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (!(part_flags & SPRITE_ANIM_PAUSED)) {
            sprite->flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        } else {
            sprite->flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        }

        entity_flags = state->creature.state_flags;
        entity_flags &= ~ACTOR_GROUNDED;
        state->creature.state_flags = entity_flags;
        entity_flags &= ACTOR_HOVERING;
        if (entity_flags == 0) {
            s32 bob_offset = entity->action_work.height;
            entity->action_count = 0;
            entity->action_work.height = 0;
            entity->height_offset.value -= bob_offset;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    state->creature.ground_height - HEIGHT_STEP) -
                        state->creature.ground_height;
                if (ground_delta < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                if (sprite->frameTable == clown_direction_frames) {
                    u16 bob_tick = entity->action_count++;
                    entity->action_work.height += rsin((s16)bob_tick * 0xAA) << 5;
                }
            }
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, state->creature.ground_height - HEIGHT_STEP);
                hover_limit = HOVER_HEIGHT;
                height_offset = entity->height_offset.parts.high;
                height_bits = entity->height_offset.parts.high;
                if (height_offset > hover_limit) {
                    entity->height_offset.parts.high = height_bits - HOVER_STEP;
                } else if (height_offset < HOVER_HEIGHT - HOVER_BAND) {
                    entity->height_offset.parts.high = height_bits + HOVER_STEP;
                }
            }
        }
    }

    entity_flags = state->creature.state_flags;
    if (entity_flags & ACTOR_REFRESH_GROUND) {
        state->creature.state_flags = entity_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            state->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            entity->height_offset.parts.high =
                entity->height_offset.parts.high + (state->creature.ground_height - ground_height);
            state->creature.ground_height = ground_height;
        }
    }

    motion->z.w.i = state->creature.ground_height + entity->height_offset.parts.high -
                            entity->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void dispatch_clown_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 distance;
    s8 room_id;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_clown_path_step(body, position, sprite, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        u8 *animation_table;

        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == clown_sleep_direction_frames) {
            return;
        }
        animation_table = clown_reset_direction_frames;
        SELECT_VIEW_FRAMES(sprite, animation_table, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == clown_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, clown_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        void *current_animation;
        u8 *animation_table;

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }
        current_animation = sprite->frameTable;
        animation_table = clown_direction_frames;
        if (current_animation != animation_table) {
            SELECT_VIEW_FRAMES(sprite, animation_table, actor->creature.facing);
            sprite->frame_ticks = 1;
            body->action_work.parts.high = 0;
            body->action_count = 0;
        }

        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, clown_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            s16 offset_delta;

            begin_carried_actor_state(body, position, sprite, actor);
            offset_delta = body->height_offset.parts.high - body->action_work.parts.high;
            body->action_work.parts.high = 0;
            body->action_count = 0;
            body->height_offset.parts.high = offset_delta;
            update_clown_parent_motion(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            if (apply_pending_actor_level_up(body, position, sprite, actor) != 0) {
                wait_to_begin_clown_replacement(body, position, sprite, actor);
                return;
            }
        }
    }

    room_id = ((s8)find_active_rect_containing_point(sprite->tile_x, sprite->tile_y));
    sprite->room_index = room_id;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x != reference_tile_object.tile_x || sprite->tile_y != reference_tile_object.tile_y)) {
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                    if (move_actor_after_in_turn_order(actor,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (resolve_clown_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |=
                    ACTOR_ACTION_AUTOMATIC;
            }

            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {

                case TURN_ACTION_ATTACK:
                case TURN_ACTION_SPECIAL:
                    if (try_clown_attack(body, position, sprite, actor) != 0) {
                        return;
                    }
                    begin_clown_attack(body, position, sprite, actor);
                    return;

                case TURN_ACTION_COMBINED_1:
                case TURN_ACTION_COMBINED_2:
                case TURN_ACTION_COMBINED_3:
                    {
                        ActorRecord *player;
                        s16 facing_angle;

                        facing_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                            &distance);
                        player = primary_actor_record;
                        actor->creature.facing = facing_angle;
                        if (player->action_id == ACTOR_STATE_ATTACK) {
                            begin_actor_spell_action(body, position, sprite, clown_spell_direction_frames, dispatch_clown_actions);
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
                    begin_actor_spell_action(body, position, sprite, clown_spell_direction_frames, dispatch_clown_actions);
                    return;

                case TURN_ACTION_UNUSED:
                case TURN_ACTION_SPECIAL_2:
                case TURN_ACTION_MOVE:
                default:
                    break;
                }
            }
        }
        choose_clown_move(body, position, sprite, actor);
        return;
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                }
            }
        }
    }
}

/* Advances a stored path step or adjusts height in place, then updates occupied tiles, facing, and
 * movement delay. */
void advance_clown_path_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 distance;
    s32 flags;
    s32 old_x;
    s32 old_y;
    s32 step_count;
    u16 energy;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    if (sprite->frameTable != clown_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, clown_direction_frames, actor->creature.facing);
    }

    if (sprite->tile_x == actor->creature.path_x[actor->creature.action_param] &&
        sprite->tile_y == actor->creature.path_y[actor->creature.action_param]) {
        energy = actor->creature.ground_height; body->height_offset.parts.high += 0x20;
        actor->creature.ground_height = energy - 0x20; actor->creature.action_param++;
    } else {
        flags = actor->creature.state_flags;
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        distance = TILE_OTHER_SIDE_COUNT_MASK;
        if (flags & ACTOR_PLAYER_SIDE) {
            distance = TILE_PLAYER_SIDE_COUNT_MASK;
        }

        update_map_cell_flags_with_item_limit(old_x, old_y, distance);

        sprite->tile_x = actor->creature.path_x[actor->creature.action_param];
        sprite->tile_y = actor->creature.path_y[actor->creature.action_param];
        actor->creature.action_param += 1;

        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                      (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

        actor->creature.facing =
            get_rounded_facing_and_rounding_flag(old_x, old_y, sprite->tile_x,
                          sprite->tile_y, &body->action_state_flags);
    }

    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;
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

/* Chooses a clear step or attack, records the actor's path, and updates occupied tiles and movement
 * counts. */
void choose_clown_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
            try_clown_attack(body, position, sprite, actor_data) == 0) {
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

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_clown_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *neighbor;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    neighbor = probe_directional_neighbor(actor, sprite->tile_x,
                                 sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return 0;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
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
        SELECT_VIEW_FRAMES(sprite, clown_attack_direction_frames, actor->creature.facing);
        prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
        actor->creature.pending_turn_updates--;
        return 1;
    }
    return -1;
}

/* Claims an
 * action slot,
 * starts the
 * directional attack
 * animation, and
 * prepares its
 * target and
 * damage state. */
void begin_clown_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(animation, clown_attack_wind_up_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            prepare_directional_attack(actor, animation, actor->creature.facing, 1, 0);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 resolve_clown_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;

    state_type = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_state_arg != 0) {
        choose_clown_move(entity, position, sprite, entity);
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
        choose_clown_move(entity, position, sprite, entity);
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
 * resumes clown actions. In TURN_FAST, sets hover height during the move and on resuming.
 */
void finish_clown_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *source, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, source, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(source, actor) > 0) {
            body->action_callback.handler = dispatch_clown_actions;
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.parts.high = HOVER_HEIGHT;
            }
        }
    } else if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
    }
}

/*
 * Runs update_linked_actor_motion and installs dispatch_clown_actions only
 * when it succeeds and the signed floor-trap check returns positive.
 */
void finish_clown_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_clown_actions;
    }
}

/* Times the attack animation and damage, spends MP, and restores normal actor movement and status. */
void update_clown_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *anim, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
    /* fallthrough */
    case ACTOR_ATTACK_WIND_UP:
        if (anim->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            anim->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, anim, actor->creature.facing, 1);
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(anim, clown_attack_wind_up_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        return;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer++;
        if ((body->action_timer == 8) || (anim->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, anim, actor->creature.facing, 1);
        }
    /* fallthrough */
    case ACTOR_ATTACK_FINISH:
        if (anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_clown_actions;
            g_dungeon_status.active_actor = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            advance_status_timers(actor);
        }
    /* fallthrough */
    default:
        break;
    }
}

/* Starts a targeted spell and linked effect, waits for its animation, and restores actor movement and
 * status. */
void update_overlay_object_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorRecord *object = actor;
    s32 is_special;
    ActorAbility *action_data;
    s16 x;
    s32 absolute_x;
    s32 y;
    s32 kind;
    void *spawn;
    SpriteFrameState *record;
    s32 state;
    u8 *direction_table;
    state = body->action_phase;
    is_special = 0;
    switch (state) {
    case ACTOR_SPELL_CAST:
        if (object->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (object->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                action_data = &object->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                action_data = &object->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                action_data = &object->creature.abilities[0];
                break;
            default:
                action_data = 0;
                break;
            }
        } else {
            kind = object->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind) {
            case TURN_ACTION_ABILITY_3:
                action_data = &object->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                action_data = &object->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                action_data = &object->creature.abilities[0];
                break;
            default:
                action_data = 0;
                break;
            }
        }
        if (action_data->id != 0) {
            x = body->action_state_flags & ~ACTION_SPELL_RELEASED;
            body->action_state_flags = x;
            x = is_special;
            if (x) {
                spawn = primary_actor_record;
                object->creature.target = spawn;
                record = NODE_HEADER(spawn)->sprite;
                x = record->tile_x;
                object->creature.target_tile_x = x;
                x = record->tile_y;
                object->creature.target_tile_y = x;
            } else {
                if (spell_definitions[action_data->id].aim == SPELL_AIM_TARGET) {
                    spawn = object->creature.target;
                    if (spawn != 0) {
                        record = NODE_HEADER(spawn)->sprite;
                        x = record->tile_x;
                        object->creature.target_tile_x = x;
                        x = record->tile_y;
                        object->creature.target_tile_y = x;
                    }
                } else {
                    spawn = scan_actor_along_heading(
                        object, sprite->tile_x, sprite->tile_y, object->creature.facing,
                        SPELL_CAST_SCAN_TILES);
                    object->creature.target = spawn;

                    absolute_x = abs(object->creature.target_tile_x);
                    y = abs(object->creature.target_tile_y);

                    object->creature.target_tile_x = absolute_x;
                    object->creature.target_tile_y = y;

                }
            }

            if (create_actor_spell_effect(object, action_data, is_special,
                              &body->action_state_flags) == 0) {
                return;
            }
            create_actor_linked_effect(object);
            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(object);
        object->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_clown_actions;
        object->creature.target_tile_y = 0;
        object->creature.target_tile_x = 0;
        object->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_SPELL_FINISH:
        if (sprite->frame_index != 4 || !(sprite->flags & SPRITE_ANIM_STEPPED)) {
            if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
                return;
            }
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        direction_table = clown_direction_frames;
        if (sprite->frameTable != direction_table) {
            SELECT_VIEW_FRAMES(sprite, direction_table, object->creature.facing);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_clown_actions;
        advance_status_timers(object);
        object->creature.target_tile_y = 0;
        object->creature.target_tile_x = 0;
        object->creature.pending_turn_updates--;
        object->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}

/* Applies a value change and damped motion, then returns the actor to its tile and restores movement. */
void update_clown_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s16 timer;
    ObjectNodeHeader *owner_node;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(entity);
        motion->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(entity->creature.movement_facing)] << 15;
        motion->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(entity->creature.movement_facing)] << 15;
        body->action_phase++;

        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, clown_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        timer = -1;
        if (entity->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        }
        body->action_timer = timer;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;

        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }

        if (body->action_timer != 0) {
            return;
        }
        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, clown_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        timer = body->action_timer;
        if (timer != 0) {
            s32 tile_coord;
            s32 offset_coord;

            tile_coord = sprite->tile_x << TILE_SHIFT;
            offset_coord = motion->x.w.i;
            offset_coord -= TILE_SIZE / 2;
            motion->velocity_x.v = ((tile_coord - offset_coord) << 15) / timer;

            offset_coord = motion->y.w.i;
            offset_coord -= TILE_SIZE / 2;
            tile_coord = sprite->tile_y << TILE_SHIFT;
            motion->velocity_y.v =
                ((tile_coord - offset_coord) << 15) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = dispatch_clown_actions;
        return;

    default:
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_clown(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_defeat_removal(body, motion, sprite, actor);
}

/* Runs the shared hop and shrink update, then clears action_work.parts.high, a height offset of the Clown. */
void shrink_hopping_clown(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
    body->action_work.parts.high = 0;
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void advance_clown_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    advance_actor_removal(body, motion, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs dispatch_clown_actions when it
 * returns nonzero.
 */
void finish_clown_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_clown_actions;
    }
}

/* Waits for a status effect to clear, updates actor status and activity counts, then restores movement. */
void update_sleeping_clown(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_state) {
    s32 actor_flags;
    u16 value;
    u16 value_offset;
    DungeonGlobalStatus *global_base;

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, clown_sleep_direction_frames, actor_state->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
        do {
            actor->action_phase++;
        } while (0);
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) != 0) {
            global_base = &g_dungeon_status;
            if (global_base->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor_state->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(actor, position, sprite, 0) != 0) {
                    return;
                }
            }
            if (actor_state->creature.mp == 0) {
                if (global_base->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(actor, position, sprite, actor_state);
                return;
            }
            if (has_pending_actor_or_turn_action(actor_state) != 0) {
                return;
            }
            actor_flags = actor_state->creature.state_flags;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(actor, position, sprite, actor_state);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(actor, position, sprite, actor_state);
                value = actor->height_offset.parts.high;
                value_offset = actor->action_work.parts.high;
                actor->action_work.parts.high = 0;
                actor->action_count = 0;
                actor->height_offset.parts.high = value - value_offset;
                update_clown_parent_motion(actor, position, sprite, actor_state);
                return;
            }
            if (actor_state->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor_state) != 0) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;
                ActorRecord *owner = primary_actor_record;

                previous_node = owner->creature.previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (move_actor_after_in_turn_order(actor_state,
                        previous_actor) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor_state);
            on_actor_status_updated(actor_state);
            if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 tile = sprite->room_index;

                if (((tile == origin->room_index) && (tile >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < 2)) {
                    if (!(generate_random_value() & 7)) {
                        end_actor_status_effects(actor_state, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) != 0) {
                return;
            }
        }
        SELECT_VIEW_FRAMES(sprite, clown_wake_direction_frames, actor_state->creature.facing);
        actor_state->creature.state_flags |= ACTOR_HOVERING;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->action_callback.handler = dispatch_clown_actions;
            return;
        }
        actor->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        actor->action_callback.handler = dispatch_clown_actions;
        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void advance_clown_mp_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *entity) {

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_anims;

        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = clown_sleep_direction_frames;
        SELECT_VIEW_FRAMES(animation, direction_anims, entity->creature.facing);
        actor->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
    {
        u32 entity_flags;

        if (entity->creature.mp != 0) {

            SELECT_VIEW_FRAMES(animation, clown_wake_direction_frames, entity->creature.facing);
            entity->creature.state_flags |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            actor->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (entity->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, position, animation, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        entity_flags = entity->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, animation, entity);
            return;
        }

        if (entity_flags & ACTOR_LIFTED) {
            u16 stored_value;
            u16 pending_decrement;

            begin_carried_actor_state(actor, position, animation, entity);
            stored_value = actor->height_offset.parts.high;
            pending_decrement = actor->action_work.parts.high;
            actor->action_work.parts.high = 0;
            actor->action_count = 0;
            actor->height_offset.parts.high = stored_value - pending_decrement;
            update_clown_parent_motion(actor, position, animation, entity);
            return;
        }

        if (entity->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            if (move_actor_after_in_turn_order(entity,
                    NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->creature.mp == 0) {
            return;
        }

        SELECT_VIEW_FRAMES(animation, clown_wake_direction_frames, entity->creature.facing);
        entity->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->action_phase++;
    }
        break;
    case ACTOR_REST_END:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->creature.state_flags &= ~ACTOR_MP_EMPTY;
            actor->action_callback.handler = dispatch_clown_actions;
        }

        return;
    }
}

/*
 * Follows the carrier while the actor is lifted, swapping the alternate frames back if it is awake and has MP. Once
 * set down, resumes clown actions if the floor trap check is positive.
 */
void update_clown_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, motion, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = dispatch_clown_actions;
    } else if (sprite->frameTable == clown_sleep_direction_frames && !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, clown_direction_frames, actor->creature.facing);
    }
}

/*
 * Runs update_thrown_actor_travel and installs dispatch_clown_actions only
 * when it succeeds and the signed floor-trap check returns positive.
 */
void finish_clown_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_clown_actions;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_clown_actions
 * when it returns nonzero.
 */
void finish_clown_terrain_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_clown_actions;
    }
}

/*
 * Runs update_actor_random_warp and installs dispatch_clown_actions when it
 * returns nonzero.
 */
void update_clown_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_clown_actions;
    }
}

/*
 * Runs check_grounded_and_enable_hover and installs dispatch_clown_actions when it
 * returns nonzero.
 */
void finish_clown_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_clown_actions;
    }
}

/*
 * Runs update_actor_fade_in and installs dispatch_clown_actions when it
 * returns nonzero.
 */
void finish_clown_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, sprite)) {
        body->action_callback.handler = dispatch_clown_actions;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_clown_actions when
 * it returns positive.
 */
void finish_clown_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_clown_actions;
    }
}

/* Projects visible sprites in the linked effect chain using the shared depth adjustment. */
s32 project_clown_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite)
{
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = clown_vertex_y_offset;

        if (!(sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(payload, position, sprite, sprite->depth_bias);
        }

        next_node = NODE_HEADER(payload)->chain_next;
        if (next_node == 0) {
            return 0;
        }
        payload = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/* Moves the effect
 * in an expanding
 * spiral, advances its
 * sprite, fades its
 * color, and expires
 * it on timeout. */
void update_expanding_spiral_effect(AngledSourceEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 life;
    s32 y_offset;
    s32 base_y;
    s32 z_step;
    void *primitive_dst;

    effect->angle -= 0x12C;
    effect->radius += 2;
    position->x.v = effect->center_x
        + (effect->radius * rcos(effect->angle) * 0x10);
    y_offset = effect->radius * rsin(effect->angle);
    primitive_dst = sprite;
    z_step = 0xFFF40000U;
    base_y = effect->center_y;
    position->z.v += z_step;
    position->y.v = base_y + (y_offset * 0x10);
    advance_sprite_animation_and_textures(primitive_dst);
    if (sprite->flags & SPRITE_ANIM_ENDED) {
        select_record_entry_and_value(sprite, (shared_sprite_entries), 0);
    }
    life = effect->lifetime;
    if (life < 0xA) {
        sprite->color.c.r = (effect->base_red * life) / 9;
        sprite->color.c.g = (effect->base_green * effect->lifetime) / 9;
        sprite->color.c.b = (effect->base_blue * effect->lifetime) / 9;
    }
    effect->lifetime--;
    if (effect->lifetime <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a green sprite at an angular offset from the source and installs its expanding spiral animation. */
void create_clown_spiral_effect(
    ActorRecord *source, ObjectPosition *origin, SpriteFrameState *unused_sprite, ActorRecord *subject, s16 angle, u16 depth_offset)
{
    ObjectNodeHeader *object;
    AngledSourceEffectBody *state;
    SpriteFrameState *display;
    ObjectPosition *transform;
    s16 wrapped_angle;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    wrapped_angle = angle;
    if (object != NULL) {
        state = NODE_BODY(object);
        state->lifetime = 0x14;
        state->radius = 0x14;
        state->angle = angle;
        object->update_callback = update_expanding_spiral_effect;
        register_node(object, project_sprite_chain);

        display = object->sprite;
        display->tpage_abr = BLEND_ADD_QUARTER;
        display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        if (rand() & 1) {
            display->flags |= SPRITE_FLIP_X;
        }

        transform = object->position;
        state->center_x = origin->x.v;
        state->center_y = origin->y.v;
        while (wrapped_angle > ANGLE_FULL_TURN) {
            wrapped_angle -= ANGLE_FULL_TURN;
        }

        transform->x.v = state->center_x + ((state->radius * rcos(wrapped_angle)) << 4);
        transform->y.v = state->center_y + ((state->radius * rsin(wrapped_angle)) << 4);
        transform->z.w.i = origin->z.w.i + depth_offset;

        display = object->sprite;
        display->scale_x = display->scale_y = ONE;
        display->color.c.r = 0x40;
        display->color.c.b = 0x40;
        display->color.c.g = 0xC0;
        state->base_red = display->color.c.r;
        state->base_green = display->color.c.g;
        state->base_blue = display->color.c.b;
        select_record_entry_and_value(display, shared_sprite_entries, 0);
        display->clut = CLUT_ID(240, 503);
        display->flags |= SPRITE_OWN_CLUT;
    }
}

/* Stops movement and waits for dungeon activity to finish, then clears the callback and counts the new
 * action. */
void wait_to_begin_clown_replacement(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    s32 kind = MONSTER_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    entity_data->action_callback.handler = wait_to_begin_clown_replacement;
    entity_data->action_id = kind;
    entity_data->action_phase = 0;
    actor->creature.pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        entity_data->action_callback.handler = 0;
        entity_data->action_id = kind;
        entity_data->action_phase = 0;
        entity_load_phase = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* Advances the transition sprite, then restores the view tint to neutral and removes the effect. */
void update_clown_overlay_then_restore_tint(MonsterTintTransition *entity, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GameWork *colors = &g_game_work;
    u16 ticks;

    if (entity->phase == 0) {
        clown_transition_sprite_source = sprite->source;
        advance_sprite_animation_and_textures(sprite);

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(entity));
            entity->ticks = 0x10;
            entity->phase++;
        }

        ticks = entity->ticks++;
        if ((ticks & 3) == 0) {
            clown_vertex_y_offset--;
            return;
        }
    } else {
        colors->view.tint.parts.r += (COLOR_NEUTRAL_LEVEL - colors->view.tint.parts.r) / entity->ticks;
        colors->view.tint.parts.g += (COLOR_NEUTRAL_LEVEL - colors->view.tint.parts.g) / entity->ticks;
        colors->view.tint.parts.b += (COLOR_NEUTRAL_LEVEL - colors->view.tint.parts.b) / entity->ticks;

        entity->ticks--;
        if (entity->ticks <= 0) {
            NODE_MARK_REMOVE(entity);
        }
    }
}

/* Loads transition effects, fades the view tint, emits particles, and starts loading the replacement
 * actor. */
void update_clown_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 status;
    ActorEffectColor *target_color;
    GameWork *scene_color = &g_game_work;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(clown_image_commands, &clown_image_load_done, 0);
        body->action_data.halves.high = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (clown_image_load_done == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(clown_image_commands, &clown_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        clown_cue_seek_done = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &clown_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = clown_cue_seek_done;
            body->action_timer = previous_ticks;
            if (status == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[get_actor_element_index(actor)];
        scene_color->view.tint.parts.r +=
            (target_color->r - scene_color->view.tint.parts.r) / body->action_timer;
        scene_color->view.tint.parts.g +=
            (target_color->g - scene_color->view.tint.parts.g) / body->action_timer;
        scene_color->view.tint.parts.b +=
            (target_color->b - scene_color->view.tint.parts.b) / body->action_timer;
        return;
    case ACTOR_REPLACE_CREATE_OVERLAY:
    {
        s16 effect_index;
        s16 spawn_count;

        node = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = update_clown_overlay_then_restore_tint;
        register_node(node, project_clown_sprite_chain);
        body->tail.scratch.clown.effect = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        node->position->z.v = position->z.v;
        clown_vertex_y_offset = -8;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, clown_cd_effect_resource_offsets[effect_index] + dungeon_resource_buffer.image_pack, 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        for (spawn_count = 0; spawn_count < 8; spawn_count++) {
            create_clown_spiral_effect(body, position, sprite, actor, rand() & ANGLE_MASK, 0);
        }
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        if (body->action_timer++ < 30) {
            s16 trail_count;

            for (trail_count = 0; trail_count < 8; trail_count++) {
                create_clown_spiral_effect(body, position, sprite, actor, rand() & ANGLE_MASK, 0);
            }
        }
        node = body->tail.scratch.clown.effect;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, clown_transition_sprite_source, clown_vertex_y_offset, &monster_replacement_complete) == 0) {
            return;
        }
        body->action_timer = 0x10;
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
        return;
    }
}
