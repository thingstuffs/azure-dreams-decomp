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
#include "dungeon/level/tile.h"

void * (*const resource16_slot0_entry0)(s16 spawn_flags, s32 tile_x, s32 tile_y, s32 spawn_height) = spawn_clown_actor;

/* Creates a Clown actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
void *spawn_clown_actor(s16 spawn_flags, s32 tile_x, s32 tile_y, s32 spawn_height)
{
    ActorRecord *result = 0;
    ObjectNodeHeader *created;
    ObjectPosition *position;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s16 saved_tile_x;
    s16 saved_tile_y;
    void *call_a0;
    void *call_a1;
    s32 kind;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    created = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (created != 0) {

        result = NODE_BODY(created);
        created->update_callback = update_clown_actor;
        result->species = MONSTER_CLOWN;
        register_node(created, project_sprite_chain);

        position = created->position;
        position->z.w.i = spawn_height;
        part_b = created->sprite;
        kind = spawn_flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = result;
        part_b->frameTable = clown_direction_frames;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            result->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            result->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= 2) {
            result->flags14 |= ACTOR_CLASS_ENABLED;
            result->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            call_a0 = created;
            if ((spawn_flags & ~3) == 0) {
                if (!(result->flags14 & ACTOR_RESIST_SLEEP)) {
                    call_a1 = position;
                    if (generate_random_value() & 1) {
                        set_or_clear_actor_status_slot(result, STATUS_SLEEP,
                            (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = clown_alt_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(created, position, part_b, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_clown_actions;
        result->flags1C |= ACTOR_HOVERING;
        actor->height_offset.parts.high = -0x20;
        try_move_actor_to_valid_position(actor, position, part_b, result);
    }
    return result;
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
            entity->movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    previous_state = entity->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, sprite, entity) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != 0) {
        update_callback(entity, motion, sprite, entity);
    }
    clown_callbacks[entity->action_id](entity, motion, sprite, entity);
    if (previous_state != entity->pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite, entity);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (!(entity->flags1C & ACTOR_HOVERING) && !(entity->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    } else {
        entity->fall_ticks = 0;
    }
    entity->height_offset.value += motion->velocity_z.v;

    part_flags = sprite->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        view_dir = VIEW_DIRECTION(state->facing);
        dir_index = view_dir;
        if (entity->sprite_direction != dir_index) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite, facing_frames[dir_index], sprite->frame_index);
            entity->sprite_direction = view_dir;
        }
        if (dir_sprite_flag[dir_index] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        apply_monster_koyaw_data(state->flags1C, &sprite->color);
        if (!(state->flags1C & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            state->flags1C &= ~ACTOR_HOVERING;
        }

        entity_flags = state->flags1C;
        entity_flags &= ~ACTOR_GROUNDED;
        state->flags1C = entity_flags;
        entity_flags &= ACTOR_HOVERING;
        if (entity_flags != 0) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                if (sprite->frameTable == clown_direction_frames) {
                    u16 bob_tick = entity->action_count++;
                    entity->action_work.height += rsin((s16)bob_tick * 0xAA) << 5;
                }
            }
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, state->ground_height - HEIGHT_STEP);
                hover_limit = -0x20;
                height_offset = entity->height_offset.parts.high;
                height_bits = entity->height_offset.parts.high;
                if (height_offset > hover_limit) {
                    entity->height_offset.parts.high = height_bits - 8;
                } else if (height_offset < -0x28) {
                    entity->height_offset.parts.high = height_bits + 8;
                }
            }
        } else {
            s32 bob_offset = entity->action_work.height;
            entity->action_count = 0;
            entity->action_work.height = 0;
            entity->height_offset.value -= bob_offset;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    state->ground_height - HEIGHT_STEP) -
                        state->ground_height;
                if (ground_delta < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    state->flags1C |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (!(part_flags & SPRITE_ANIM_PAUSED)) {
            sprite->flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        } else {
            sprite->flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        }

        entity_flags = state->flags1C;
        entity_flags &= ~ACTOR_GROUNDED;
        state->flags1C = entity_flags;
        entity_flags &= ACTOR_HOVERING;
        if (entity_flags == 0) {
            s32 bob_offset = entity->action_work.height;
            entity->action_count = 0;
            entity->action_work.height = 0;
            entity->height_offset.value -= bob_offset;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    state->ground_height - HEIGHT_STEP) -
                        state->ground_height;
                if (ground_delta < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    state->flags1C |= ACTOR_GROUNDED;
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
                sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, state->ground_height - HEIGHT_STEP);
                hover_limit = -0x20;
                height_offset = entity->height_offset.parts.high;
                height_bits = entity->height_offset.parts.high;
                if (height_offset > hover_limit) {
                    entity->height_offset.parts.high = height_bits - 8;
                } else if (height_offset < -0x28) {
                    entity->height_offset.parts.high = height_bits + 8;
                }
            }
        }
    }

    entity_flags = state->flags1C;
    if (entity_flags & ACTOR_REFRESH_GROUND) {
        state->flags1C = entity_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            state->ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            entity->height_offset.parts.high =
                entity->height_offset.parts.high + (state->ground_height - ground_height);
            state->ground_height = ground_height;
        }
    }

    motion->z.w.i = state->ground_height + entity->height_offset.parts.high -
                            entity->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void dispatch_clown_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *creature) {
    u16 distance;
    s8 room_id;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_clown_path_step(actor, position, sprite, creature);
        return;
    }
    if (creature->mp == 0) {
        u8 *animation_table;

        advance_actor_pending_action(actor, position, sprite, creature);
        if (sprite->frameTable == clown_alt_direction_frames) {
            return;
        }
        animation_table = clown_reset_direction_frames;
        sprite->frameTable = animation_table;
        select_sprite_entry(sprite,
            animation_table[VIEW_DIRECTION(creature->facing)],
            0);
        return;
    }

    if (creature->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == clown_alt_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            creature->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(actor, position, sprite, clown_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        void *current_animation;
        u8 *animation_table;

        if (creature->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, creature);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {
            actor->action_id = ACTOR_STATE_NO_OP;
        }
        current_animation = sprite->frameTable;
        animation_table = clown_direction_frames;
        if (current_animation != animation_table) {
            sprite->frameTable = animation_table;
            select_sprite_entry(sprite,
                animation_table[VIEW_DIRECTION(creature->facing)],
                0);
            sprite->frame_ticks = 1;
            actor->action_work.parts.high = 0;
            actor->action_count = 0;
        }

        creature->flags1C |= ACTOR_HOVERING;
        actor->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (creature->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, sprite, clown_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (creature->flags1C & ACTOR_LIFTED) {
            s16 offset_delta;

            begin_actor_move_to_target_facing(actor, position, sprite, creature);
            offset_delta = actor->height_offset.parts.high - actor->action_work.parts.high;
            actor->action_work.parts.high = 0;
            actor->action_count = 0;
            actor->height_offset.parts.high = offset_delta;
            update_clown_parent_motion(actor, position, sprite, creature);
            return;
        }

        if (can_entity_gain_level(creature) != 0) {
            if (process_selected_actor_record(actor, position, sprite, creature) != 0) {
                wait_for_clown_action_slot(actor, position, sprite, creature);
                return;
            }
        }
    }

    room_id = ((s8)find_active_rect_containing_point(sprite->tile_x, sprite->tile_y));
    sprite->room_index = room_id;

    if (creature->pending_turn_updates > 0) {
        if (creature->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(creature);
            return;
        }
        if ((sprite->tile_x != reference_tile_object.tile_x || sprite->tile_y != reference_tile_object.tile_y)) {
            if (!(creature->action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                    if (check_entity_relation(creature,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (relink_clown_path(actor, position, sprite, 0) == 0) {
                    return;
                }
                creature->action_flags |=
                    ACTOR_ACTION_AUTOMATIC;
            }

            if (creature->action_flags & ACTOR_ACTION_PENDING) {
                switch ((creature->action_flags & ACTOR_ACTION_CODE_MASK) - 1) {

                case TURN_ACTION_ATTACK - 1:
                case TURN_ACTION_SPECIAL - 1:
                    if (try_clown_attack(actor, position, sprite, creature) != 0) {
                        return;
                    }
                    begin_clown_attack(actor, position, sprite, creature);
                    return;

                case TURN_ACTION_COMBINED_1 - 1:
                case TURN_ACTION_COMBINED_2 - 1:
                case TURN_ACTION_COMBINED_3 - 1:
                    {
                        ActorRecord *player;
                        s16 facing_angle;

                        facing_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x,sprite->tile_y,reference_tile_object.tile_x,reference_tile_object.tile_y,
                            &distance);
                        player = primary_actor_record;
                        creature->facing = facing_angle;
                        if (player->action_id == ACTOR_STATE_ATTACK) {
                            begin_actor_spell_action(actor, position, sprite, clown_spell_direction_frames, dispatch_clown_actions);
                            return;
                        }
                    }

                /* fallthrough */
                case TURN_ACTION_WAIT - 1:
                    update_actor_status_and_mp(creature);
                    return;

                case TURN_ACTION_ABILITY_1 - 1:
                case TURN_ACTION_ABILITY_2 - 1:
                case TURN_ACTION_ABILITY_3 - 1:
                    begin_actor_spell_action(actor, position, sprite, clown_spell_direction_frames, dispatch_clown_actions);
                    return;

                case TURN_ACTION_UNUSED - 1:
                case TURN_ACTION_SPECIAL_2 - 1:
                case TURN_ACTION_MOVE - 1:
                default:
                    break;
                }
            }
        }
        choose_clown_move(actor, position, sprite, creature);
        return;
    }

    if (!(creature->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(creature->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    creature->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,sprite->tile_y,reference_tile_object.tile_x,reference_tile_object.tile_y,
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

    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }
    if (actor->movement_queue_state <= actor->action_param) {
        return;
    }

    if (sprite->frameTable != clown_direction_frames) {
        sprite->frameTable = clown_direction_frames;
        select_sprite_entry(sprite,
                      clown_direction_frames[VIEW_DIRECTION(actor->facing)],
                      0);
    }

    if (sprite->tile_x == actor->path_x[actor->action_param] &&
        sprite->tile_y == actor->path_y[actor->action_param]) {
        energy = actor->ground_height; body->height_offset.parts.high += 0x20;
        actor->ground_height = energy - 0x20; actor->action_param++;
    } else {
        flags = actor->flags1C;
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        distance = TILE_OTHER_SIDE_COUNT_MASK;
        if (flags & ACTOR_PLAYER_SIDE) {
            distance = TILE_PLAYER_SIDE_COUNT_MASK;
        }

        update_map_cell_flags_with_item_limit(old_x, old_y, distance);

        sprite->tile_x = actor->path_x[actor->action_param];
        sprite->tile_y = actor->path_y[actor->action_param];
        actor->action_param += 1;

        cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                      (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

        actor->facing =
            get_rounded_facing_and_rounding_flag(old_x, old_y, sprite->tile_x,
                          sprite->tile_y, &body->action_state_flags);
    }

    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;
    actor->flags1C |= ACTOR_REFRESH_GROUND;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->movement_queue_state;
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

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor_data->movement_queue_state >= 0) {
        if (actor_data->ai_mode >= 2 ||
            try_clown_attack(body, position, sprite, actor_data) == 0) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if (g_dungeon_status.active_actor == actor_data) {
            actor_data->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(dungeon_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor_data, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor_data->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            blocker = find_adjacent_actor(actor_data, sprite->tile_x, sprite->tile_y);
            if (blocker != 0) {
                SpriteFrameState *blocker_sprite = NODE_HEADER(blocker)->sprite;
                s16 target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y, blocker_sprite->tile_x, blocker_sprite->tile_y,
                    &body->action_state_flags);
                actor_data->facing = target_angle;
                actor_data->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor_data->flags14 & ACTOR_CONFUSION_ROLLED)) {
                actor_data->flags14 |= ACTOR_CONFUSION_ROLLED;
                actor_data->facing +=
                    (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y,
                actor_data->facing) != 0) {
                actor_data->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor_data->action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s16 target_angle;
                u16 target_x;
                u16 target_y;
                target_x = reference_tile_object.tile_x +
                    dir_step_x[(actor_data->approach_direction + (primary_actor_record->facing >> 9)) & 7];
                target_y = reference_tile_object.tile_y +
                    dir_step_y[(actor_data->approach_direction + (primary_actor_record->facing >> 9)) & 7];

                if (sprite->tile_x == target_x &&
                    sprite->tile_y == target_y) {
                    actor_data->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    target_x, target_y, &body->action_state_flags);
                actor_data->facing = target_angle;
                if ((s16)check_directional_move_and_terrain(target_angle, sprite, actor_data,
                    HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor_data->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &body->action_state_flags);
                }
                if (test_neighbor_position_relation(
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
    } else if (!(actor_data->action_flags & ACTOR_ACTION_PENDING)) {
        blocker = probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y,
            actor_data->facing);
        if (blocker != 0 &&
            (blocker->flags1C & ACTOR_PLAYER_SIDE) &&
            get_actor_height_difference(blocker, actor_data) < 0x81) {
            if (check_diagonal_side_height(
                    (actor_data->facing >> 9) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                        actor_data->ground_height - HEIGHT_STEP) != 0) {
                actor_data->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }

        if (actor_data->flags1C & ACTOR_PLAYER_AWARE) {
            SpriteFrameState *target_position = &reference_tile_object;
            actor_data->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                target_position->tile_x, target_position->tile_y, &body->action_state_flags);
            if (test_neighbor_position_relation(
                    sprite->tile_x, sprite->tile_y,
                    target_position->tile_x, target_position->tile_y) != 0) {
                if (get_actor_height_difference(primary_actor_record, actor_data) < 0x81) {
                    if (check_diagonal_side_height(
                            (actor_data->facing >> 9) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                                actor_data->ground_height - HEIGHT_STEP) != 0) {
                        actor_data->movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                }
            }
        } else {
            select_actor_route_target(sprite, body->route_room, actor_data,
                          &body->action_state_flags);
        }
    }

    for (turn_index = 0; turn_index < 8; turn_index++) {
        facing_or_flags = actor_data->facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            trial_angle = facing_or_flags - actor_turn_angle_offsets[turn_index];
        } else {
            trial_angle = actor_data->facing + actor_turn_angle_offsets[turn_index];
        }

        if ((s16)check_directional_move_and_terrain(trial_angle, sprite, actor_data, HEIGHT_STEP) > MOVE_BLOCKED) {
            short *x_step;

            if (turn_index >= 3 && limit_detour != 0) {
                actor_data->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            actor_data->facing = trial_angle;
            actor_data->path_x[actor_data->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor_data->path_y[actor_data->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor_data->movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                sprite->tile_x, sprite->tile_y,
                (actor_data->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

            x_step = dir_step_x;
            step_offset = FACING_DIRECTION(actor_data->facing);
            x_step += step_offset;
            sprite->tile_x += *x_step;
            sprite->tile_y += dir_step_y[step_offset];

            cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                (actor_data->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }

        if (turn_index == 0 &&
            (reference_tile_object.tile_x != sprite->tile_x ||
                reference_tile_object.tile_y != sprite->tile_y)) {
            if (check_entity_relation(actor_data,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }
    }

    if (turn_index >= 8) {
        s32 progress = actor_data->movement_queue_state;
        progress &= PATH_LENGTH_MASK;
        actor_data->movement_queue_state = progress;
        facing_or_flags = actor_data->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor_data->action_flags = facing_or_flags;
        update_actor_status_and_mp(actor_data);
        return;
    }

    actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor_data->pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor_data->pending_turn_updates == 0) {
        actor_data->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    turn_index = sample_terrain_surface_height(tile_center(sprite->tile_x),
        tile_center(sprite->tile_y), actor_data->ground_height - HEIGHT_STEP);
    if (turn_index < TERRAIN_NO_FLOOR) {
        actor_data->ground_height = turn_index;
    }
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_clown_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *neighbor;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    neighbor = probe_directional_neighbor(actor, sprite->tile_x,
                                 sprite->tile_y, actor->facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return 0;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + 0x40) >= 0x81U) {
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
        actor->accuracy = 0x7C;
        actor->attack_bonus = 0;
        sprite->frameTable = clown_attack_direction_frames;
        select_sprite_entry(
            sprite,
            clown_attack_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        actor->pending_turn_updates--;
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
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            animation->frameTable = clown_frame_set;
            select_sprite_entry(animation, clown_frame_set[VIEW_DIRECTION(actor->facing)], 0);
            actor->pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            prepare_directional_attack(actor, animation, actor->facing, 1, 0);
            actor->accuracy = 0x7C;
            actor->attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 relink_clown_path(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;

    state_type = relink_entity_and_clear_high_flag(position, sprite, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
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
        entity->movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(entity) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->movement_queue_state &= PATH_LENGTH_MASK;
        if ((g_dungeon_status.flags & TURN_PLAYER_STEP) == 0) {
            result = 1;
            return result;
        }
        break;
    }
    result = 0;
    entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return result;
}

/*
 * Spends MP and advances status timers when movement completes, resuming the actor handler only
 * after a positive signed floor-trap check. Sets the secondary timer to -0x20 under dungeon flag
 * 0x80 during movement or after an accepted trap check. /
 */
void finish_clown_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *source, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, source, actor) != 0) {
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);
        if (check_actor_floor_trap(source, actor) > 0) {
            body->action_callback.handler = dispatch_clown_actions;
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.parts.high = -0x20;
            }
        }
    } else if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = -0x20;
    }
}

/*
 * Runs update_linked_actor_motion and installs dispatch_clown_actions only
 * when it succeeds and the signed floor-trap check returns positive.
 */
void finish_clown_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.address = &dispatch_clown_actions;
    }
}

/* Times the attack animation and damage, spends MP, and restores normal actor movement and status. */
void finish_actor_action_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *anim, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
    /* fallthrough */
    case ACTOR_ATTACK_WIND_UP:
        if (anim->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            anim->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, anim,actor->facing,1);
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        anim->frameTable = clown_frame_set;
        select_sprite_entry(anim,clown_frame_set[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_timer = 0;
        body->action_phase++;
        play_sound_if_enabled(0x804);
        return;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer++;
        if ((body->action_timer == 8) || (anim->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, anim,actor->facing,1);
        }
    /* fallthrough */
    case ACTOR_ATTACK_FINISH:
        if (anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_clown_actions;
            g_dungeon_status.active_actor = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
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
    u32 kind_index;
    void *spawn;
    SpriteFrameState *record;
    s32 state;
    u8 *direction_table;
    state = body->action_phase;
    is_special = 0;
    switch (state) {
    case ACTOR_SPELL_CAST:
        if (object->flags1C & ACTOR_PLAYER_SIDE) {
            kind_index = (object->action_flags & ACTOR_ACTION_CODE_MASK) - 1;
            switch (kind_index) {
            case TURN_ACTION_COMBINED_3 - 1:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3 - 1:
                action_data = &object->abilities[2];
                break;
            case TURN_ACTION_COMBINED_2 - 1:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2 - 1:
                action_data = &object->abilities[1];
                break;
            case TURN_ACTION_COMBINED_1 - 1:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1 - 1:
                action_data = &object->abilities[0];
                break;
            default:
                action_data = 0;
                break;
            }
        } else {
            kind = object->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind) {
            case TURN_ACTION_ABILITY_3:
                action_data = &object->abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                action_data = &object->abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                action_data = &object->abilities[0];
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
                object->target = spawn;
                record = NODE_HEADER(spawn)->sprite;
                x = record->tile_x;
                object->target_tile_x = x;
                x = record->tile_y;
                object->target_tile_y = x;
            } else {
                if (item_action_definitions[action_data->id].kind == SPELL_AIM_TARGET) {
                    spawn = object->target;
                    if (spawn != 0) {
                        record = NODE_HEADER(spawn)->sprite;
                        x = record->tile_x;
                        object->target_tile_x = x;
                        x = record->tile_y;
                        object->target_tile_y = x;
                    }
                } else {
                    spawn = scan_actor_along_heading(
                        object,sprite->tile_x,sprite->tile_y,object->facing,
                        0x10);
                    object->target = spawn;

                    absolute_x = abs(object->target_tile_x);
                    y = abs(object->target_tile_y);

                    object->target_tile_x = absolute_x;
                    object->target_tile_y = y;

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
        set_record_integer_tile_center(position,sprite->tile_x,sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(object);
        object->pending_turn_updates--;
        body->action_callback.handler = dispatch_clown_actions;
        object->target_tile_y = 0;
        object->target_tile_x = 0;
        object->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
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
        set_record_integer_tile_center(position,sprite->tile_x,sprite->tile_y);

        direction_table = clown_direction_frames;
        if (sprite->frameTable != direction_table) {
            sprite->frameTable = direction_table;
            select_sprite_entry(
                sprite,direction_table[VIEW_DIRECTION(object->facing)],
                0);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_clown_actions;
        advance_status_timers(object);
        object->target_tile_y = 0;
        object->target_tile_x = 0;
        object->pending_turn_updates--;
        object->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}

/* Applies a value change and damped motion, then returns the actor to its tile and restores movement. */
void damp_actor_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s16 timer;
    s32 x_speed_or_entity;
    s32 velocity_z;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(entity->movement_facing)] << 15;
        motion->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(entity->movement_facing)] << 15;
        body->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, clown_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        timer = -1;
        if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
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
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, clown_defeat_direction_frames);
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

            tile_coord = sprite->tile_x << 6;
            offset_coord = motion->x.w.i;
            offset_coord -= TILE_SIZE / 2;
            motion->velocity_x.v = ((tile_coord - offset_coord) << 15) / timer;

            offset_coord = motion->y.w.i;
            offset_coord -= TILE_SIZE / 2;
            tile_coord = sprite->tile_y << 6;
            motion->velocity_y.v =
                ((tile_coord - offset_coord) << 15) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion,sprite->tile_x,sprite->tile_y);

        x_speed_or_entity = (s32)g_dungeon_status.pending_display_owner;
        if (x_speed_or_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = x_speed_or_entity & ~DISPLAY_OWNER_BUSY;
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

/* Runs the shared hop and shrink update, then clears the halfword at offset 0xA2. */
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
void advance_clown_status_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_state) {
    s32 actor_flags;
    u16 value;
    u16 value_offset;
    DungeonGlobalStatus *global_base;

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = clown_alt_direction_frames;
        select_sprite_entry(sprite,
            clown_alt_direction_frames[VIEW_DIRECTION(actor_state->facing)],
            0);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
        do {
            actor->action_phase++;
        } while (0);
        return;

    case ACTOR_REST_WAIT:
        if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) != 0) {
            global_base = &g_dungeon_status;
            if (global_base->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor_state->hp_delta != 0) {
                if (begin_ready_actor_directional_action(actor, position, sprite, 0) != 0) {
                    return;
                }
            }
            if (actor_state->mp == 0) {
                if (global_base->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                advance_actor_pending_action(actor, position, sprite, actor_state);
                return;
            }
            if (has_pending_actor_or_turn_action(actor_state) != 0) {
                return;
            }
            actor_flags = actor_state->flags1C;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(actor, position, sprite, actor_state);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(actor, position, sprite, actor_state);
                value = actor->height_offset.parts.high;
                value_offset = actor->action_work.parts.high;
                actor->action_work.parts.high = 0;
                actor->action_count = 0;
                actor->height_offset.parts.high = value - value_offset;
                update_clown_parent_motion(actor, position, sprite, actor_state);
                return;
            }
            if (actor_state->pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor_state) != 0) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;
                ActorRecord *owner = primary_actor_record;

                previous_node = owner->previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (check_entity_relation(actor_state,
                        previous_actor) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor_state);
            on_actor_status_updated(actor_state);
            if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 tile = sprite->room_index;

                if (((tile == origin->room_index) && (tile >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < 2)) {
                    if (!(generate_random_value() & 7)) {
                        clear_slots_of_type(actor_state, STATUS_SLEEP);
                    }
                }
            }
            if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) != 0) {
                return;
            }
        }
        sprite->frameTable = clown_frame_set_1;
        select_sprite_entry(sprite,
            clown_frame_set_1[VIEW_DIRECTION(actor_state->facing)],
            0);
        actor_state->flags1C |= ACTOR_HOVERING;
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
        direction_anims = clown_alt_direction_frames;
        animation->frameTable = direction_anims;
        select_sprite_entry(animation,
            direction_anims[VIEW_DIRECTION(entity->facing)],
            0);
        actor->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
    {
        u32 entity_flags;

        if (entity->mp != 0) {

            animation->frameTable = clown_frame_set_1;
            select_sprite_entry(animation,
                clown_frame_set_1[VIEW_DIRECTION(entity->facing)],
                0);
            entity->flags1C |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            actor->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, animation, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        entity_flags = entity->flags1C;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, animation, entity);
            return;
        }

        if (entity_flags & ACTOR_LIFTED) {
            u16 stored_value;
            u16 pending_decrement;

            begin_actor_move_to_target_facing(actor, position, animation, entity);
            stored_value = actor->height_offset.parts.high;
            pending_decrement = actor->action_work.parts.high;
            actor->action_work.parts.high = 0;
            actor->action_count = 0;
            actor->height_offset.parts.high = stored_value - pending_decrement;
            update_clown_parent_motion(actor, position, animation, entity);
            return;
        }

        if (entity->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            if (check_entity_relation(entity,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->mp == 0) {
            return;
        }

        animation->frameTable = clown_frame_set_1;
        select_sprite_entry(animation,
            clown_frame_set_1[VIEW_DIRECTION(entity->facing)],
            0);
        entity->flags1C |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->action_phase++;
    }
        break;
    case ACTOR_REST_END:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->flags1C &= ~ACTOR_MP_EMPTY;
            actor->action_callback.handler = dispatch_clown_actions;
        }

        return;
    }
}

/*
 * Resumes the main actor handler after parent motion completes and the signed floor-trap check is
 * positive; during motion, restores movement frames when the alternate table is active and flags
 * 0x208 are clear.
 */
void update_clown_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
 if(update_actor_transform_from_parent(body,motion,sprite,actor)!=0) {
  if(check_actor_floor_trap(sprite,actor)>0) body->action_callback.handler=dispatch_clown_actions;
 } else if(sprite->frameTable==clown_alt_direction_frames && !(actor->flags1C&(ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
  sprite->frameTable=clown_direction_frames;
  select_sprite_entry(sprite,clown_direction_frames[VIEW_DIRECTION(actor->facing)],0);
 }
}

/*
 * Runs update_thrown_actor_travel and installs dispatch_clown_actions only
 * when it succeeds and the signed floor-trap check returns positive.
 */
void finish_clown_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.address = &dispatch_clown_actions;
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
 * Runs propagate_actor_action_flag and installs dispatch_clown_actions when it
 * returns nonzero.
 */
void finish_clown_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (propagate_actor_action_flag(body, motion, sprite, actor)) {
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
s32 project_clown_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite, s32 unused)
{
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = clown_fade_count;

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
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a green sprite at an angular offset from the source and installs its expanding spiral animation. */
void create_angled_source_effect(
    ActorRecord *source, ObjectPosition *origin, SpriteFrameState *unused_sprite, ActorRecord *subject, s16 angle, u16 depth_offset)
{
    ObjectNodeHeader *object;
    AngledSourceEffectBody *state;
    SpriteFrameState *display;
    ObjectPosition *transform;
    s16 wrapped_angle;

    object = allocate_flagged_object_node(0x212);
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
        while (wrapped_angle >= 0x1001) {
            wrapped_angle -= 0x1000;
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
        display->clut = 0x7DCF;
        display->flags |= SPRITE_OWN_CLUT;
    }
}

/* Stops movement and waits for dungeon activity to finish, then clears the callback and counts the new
 * action. */
void wait_for_clown_action_slot(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    s32 kind = CLOWN_STATE_REPLACEMENT;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    entity_data->action_callback.handler = wait_for_clown_action_slot;
    entity_data->action_id = kind;
    entity_data->action_phase = 0;
    actor->pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        entity_data->action_callback.handler = 0;
        entity_data->action_id = kind;
        entity_data->action_phase = 0;
        actor_action_reset_value = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* Advances the transition sprite, then restores the view tint to neutral and removes the effect. */
void fade_entity_colors_to_neutral(MonsterTintTransition *entity, ObjectPosition *unused_position, SpriteFrameState *sprite)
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
            clown_fade_count--;
            return;
        }
    } else {
        colors->view.tint.parts.tint_r += (0x80 - colors->view.tint.parts.tint_r) / entity->ticks;
        colors->view.tint.parts.tint_g += (0x80 - colors->view.tint.parts.tint_g) / entity->ticks;
        colors->view.tint.parts.tint_b += (0x80 - colors->view.tint.parts.tint_b) / entity->ticks;

        entity->ticks--;
        if (entity->ticks <= 0) {
            NODE_MARK_REMOVE(entity);
        }
    }
}

/* Loads transition effects, fades the view tint, emits particles, and starts loading the replacement
 * actor. */
void advance_clown_cd_cue_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 status;
    ActorEffectColor *target_color;
    GameWork *scene_color = &g_game_work;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    switch (body->action_phase) {
    case 0:
        body->action_phase++;
        return;
    case 1:
        run_cd_image_commands(clown_image_commands, &clown_image_load_done, 0);
        body->action_data.halves.high = 0;
        body->action_phase++;
        actor->action_param = actor->facing;
        actor->flags1C &= ~ACTOR_HOVERING;
    /* fallthrough */
    case 2:
        direction = VIEW_DIRECTION(actor->facing);
        if (clown_image_load_done == 0 || direction != 2) {
            if (direction == 2) {
                return;
            }
            actor->facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(clown_image_commands, &clown_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, 0x04000AD4, 0x05000CC4);
        Control_CD(CdlSeekL, (void *)read_stream_cue_start_offset(), NULL);
        clown_effect_load_done = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &clown_effect_load_done);
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case 3:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = clown_effect_load_done;
            body->action_timer = previous_ticks;
            if (status == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[lookup_masked_byte_table(actor)];
        scene_color->view.tint.parts.tint_r +=
            (target_color->r - scene_color->view.tint.parts.tint_r) / body->action_timer;
        scene_color->view.tint.parts.tint_g +=
            (target_color->g - scene_color->view.tint.parts.tint_g) / body->action_timer;
        scene_color->view.tint.parts.tint_b +=
            (target_color->b - scene_color->view.tint.parts.tint_b) / body->action_timer;
        return;
    case 4:
    {
        s16 effect_index;
        s16 spawn_count;

        node = allocate_flagged_object_node(0x12);
        if (node == NULL) {
            return;
        }
        node->update_callback = fade_entity_colors_to_neutral;
        register_node(node, project_clown_sprite_chain);
        body->tail.scratch.clown.effect = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        node->position->z.v = position->z.v;
        clown_fade_count = -8;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = lookup_masked_byte_table(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, clown_cd_effect_resource_offsets[effect_index] + dungeon_resource_buffer, 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        for (spawn_count = 0; spawn_count < 8; spawn_count++) {
            create_angled_source_effect(body, position, sprite, actor, rand() & 0xFFF, 0);
        }
        return;
    }
    case 5:
        if (body->action_timer++ < 30) {
            s16 trail_count;

            for (trail_count = 0; trail_count < 8; trail_count++) {
                create_angled_source_effect(body, position, sprite, actor, rand() & 0xFFF, 0);
            }
        }
        node = body->tail.scratch.clown.effect;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_phase++;
        }
    /* fallthrough */
    case 6:
        if (body->action_phase != 6) {
            return;
        }
        if (create_status_linked_render_effect(position, clown_transition_sprite_source, clown_fade_count, &staged_spawn_count) == 0) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        decrement_monster_entry_count(actor->species, 3);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        /* Active node dispatch tests the sign bit of this callback word. */
        *(u32 *)&node->update_callback |= 0x80000000;
        return;
    case 7:
        actor->target = advance_staged_entity_load(sprite, actor);
        return;
    }
}
