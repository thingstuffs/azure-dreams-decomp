#include "shared/direction.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/monster/action_effects.h"
#include "dungeon/player/object/experience.h"
#include "dungeon/level/tile_flags.h"
#include "shared/object_node.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Volcano actor spawning, movement, attacks, spell sequences, and sprite effects. */
#include "dungeon/system.h"
#include "engine/cd.h"
#include "engine/scene.h"
#include "dungeon/monster/volcano.h"
#include "shared/actor_action_flags.h"
#include "shared/object_flags.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/actor/animation.h"

ActorRecord *(*const e0365c_spawn_entry)(s16,s16,s16,s16) = spawn_mode_dependent_112_object;
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Creates a Volcano actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_mode_dependent_112_object(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    SpriteFrameState *sprite;
    ActorRecord *state;
    ActorRecord *actor = 0;
    ObjectNodeHeader *object;
    ObjectPosition *motion;
    s32 kind;
    s8 saved_tile_x; s8 saved_tile_y;
    saved_tile_x = tile_x; saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object) {
        actor = NODE_BODY(object);
        actor->species = MONSTER_VOLCANO;
        register_node(object, project_sprite_chain);
        motion = object->position;
        kind = flags & 3;
        motion->z.w.i = spawn_height;
        sprite = object->sprite;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_y;
        state = actor;
        if (kind == 1) {
            actor->action_callback.handler = update_volcano_turn_action;
            actor->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            actor->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            sprite->frameTable = volcano_frame_set_6;
        } else if (kind >= 2) {
            actor->action_callback.handler = update_volcano_turn_action;
            actor->flags14 |= ACTOR_CLASS_ENABLED;
            actor->flags1C |= ACTOR_PLAYER_SIDE;
            sprite->frameTable = volcano_frame_set_6;
        } else if ((flags & ~3) == 0) {
            if (!(actor->flags14 & ACTOR_RESIST_SLEEP) && (generate_random_value() & 1)) {
                set_or_clear_actor_status_slot(actor, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                sprite->frameTable = volcano_frame_set_2;
            }
            state->action_callback.handler = update_volcano_turn_action;
            sprite->frameTable = volcano_frame_set_6;
        } else { actor->action_callback.handler = update_volcano_turn_action;
            sprite->frameTable = volcano_frame_set_6;
        }
        object->update_callback = update_volcano_motion_and_facing;
        initialize_actor_sprite_and_animation(object, motion, sprite, flags);
        state->action_id = ACTOR_STATE_NONE;
        state->route_room = -1;
        try_move_actor_to_valid_position(state, motion, sprite, actor);
    }
    return actor;
}
#include "dungeon/monster/volcano.h"

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_volcano_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *monster)
{
    ActorRecord *actor = entity;
    s32 direction;
    s16 direction_copy;
    s16 old_direction;
    ActorActionHandler callback;
    u16 monster_flags;
    s16 floor_height;
    s16 actor_height;
    s16 direction_index;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = entity->action_callback.handler;
        if (early_callback == update_volcano_turn_action) {
            early_callback(entity, motion, monster, entity);
        } else {
            entity->movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }


    old_direction = entity->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, monster, entity) != 0) {
        return;
    }

    monster_flags = monster->flags;
    if (!(monster_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(entity->facing);
        direction_index = direction;
        direction_copy = direction;

        if (entity->sprite_direction != direction_index) {
            u8 *tile_map = monster->frameTable;
            if (tile_map != 0) {
                select_indirect_table_entry(monster, tile_map[direction_index], monster->frame_index);
            }
            entity->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_copy] != 0) {
            monster->flags |= SPRITE_FLIP_X;
        } else {
            monster->flags &= ~SPRITE_FLIP_X;
        }

        if (!(actor->flags1C & ACTOR_PARALYZED)) {
            if (!(monster->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(monster);
            }
            apply_monster_koyaw_data(actor->flags1C, &monster->color);
        } else {
            monster->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            apply_monster_koyaw_data(actor->flags1C, &monster->color);
        }
    } else {
        if (monster_flags & SPRITE_ANIM_PAUSED) {
            monster->flags = monster_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            monster->flags = monster_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
    }

    callback = entity->action_callback.handler;
    if (callback != 0) {
        callback(entity, motion, monster, actor);
    }

    volcano_callbacks[entity->action_id](entity, motion, monster, actor);

    if (old_direction != actor->pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, monster, actor);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (entity->action_state_flags & ACTION_NO_GRAVITY) {
        entity->fall_ticks = 0;
    } else {
        motion->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    }

    entity->height_offset.value += motion->velocity_z.v;

    if (!(entity->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                              actor->ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            actor_height = actor->ground_height;
            if (entity->height_offset.parts.high + actor_height < floor_height) {
                /* Clears the bit in the 16-bit word action_state_flags, where it is not kept; no effect. */
                entity->action_state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= actor_height) {
                    entity->height_offset.value = 0;
                } else {
                    entity->height_offset.parts.high = floor_height - actor->ground_height;
                }

                motion->velocity_z.v = 0;
                actor->flags1C |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
            }
            if (actor->flags1C & ACTOR_REFRESH_GROUND) {
                actor->flags1C &= ~ACTOR_REFRESH_GROUND;
                floor_height = sample_terrain_surface_height(tile_center(monster->tile_x),
                    tile_center(monster->tile_y),
                                      actor->ground_height - HEIGHT_STEP);
                entity->height_offset.parts.high += actor->ground_height - floor_height;
                actor->ground_height = floor_height;
            }
        } else {
            actor->flags1C &= ~ACTOR_GROUNDED;
        }
    } else {
        actor->flags1C &= ~ACTOR_GROUNDED;
    }

    motion->z.w.i =
        actor->ground_height + entity->height_offset.parts.high;
    monster->flags |= SPRITE_UPDATED_THIS_FRAME;

}
#include "dungeon/monster/volcano.h"

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void update_volcano_turn_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite_in, ActorRecord *actor) {
    ActorRecord *status;
    u8 *anim_table;
    s8 tile_record;
    u16 direction_aux;
    u32 initial_flags = g_dungeon_status.flags;

    status = actor;

    if (initial_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_actor_path_step(body, position, sprite_in, status);
        return;
    }


    if (status->mp == 0) {
        advance_actor_pending_action(body, position, sprite_in, status);
        if (sprite_in->frameTable == volcano_frame_set_2) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite_in, volcano_frame_set_7, status->facing);
        return;
    }

    if (status->flags1C & ACTOR_ASLEEP) {
        if (sprite_in->frameTable == volcano_frame_set_2) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            status->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, position, sprite_in, volcano_frame_set_7)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {

        if (status->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite_in, status);
            return;
        }


        if (body->action_id != ACTOR_STATE_NO_OP) {
            anim_table = volcano_frame_set_1;
            if (sprite_in->frameTable != anim_table) {
                SELECT_VIEW_FRAMES(sprite_in, anim_table, status->facing);
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (status->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite_in, volcano_hurt_direction_frames)) {
                return;
            }
        }

        if (status->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite_in, status);
            update_actor_landing_and_trap(body, position, sprite_in, status);
            return;
        }

        if (can_entity_gain_level(status) != 0) {
            process_selected_actor_record(body, position, sprite_in, status);
        }
    }

    tile_record = find_active_rect_containing_point(sprite_in->tile_x, sprite_in->tile_y);
    sprite_in->room_index = tile_record;

    if (status->pending_turn_updates > 0) {
        if (status->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(status);
            return;
        }
        if (sprite_in->tile_x == reference_tile_object.tile_x && sprite_in->tile_y == reference_tile_object.tile_y) {
            update_actor_targeting_and_movement(body, position, sprite_in, status);
            return;
        }
        if (!(status->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;

                previous_node = primary_actor_record->previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (check_entity_relation(status,
                        previous_actor) != 0) {
                    return;
                }
            }
            if (select_actor_relation_state(body, position, sprite_in, 0) == 0) {
                return;
            }
            status->action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(status->action_flags & ACTOR_ACTION_PENDING)) {
                update_actor_targeting_and_movement(body, position, sprite_in, status);
                return;
            }
        }

        switch (status->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
            if (begin_actor_directional_attack(body, position, sprite_in, status) == 0) {
                begin_actor_attack_after_status_check(body, position, sprite_in, status);
            }
            return;

        case TURN_ACTION_SPECIAL:
            if (status->flags1C & ACTOR_CONFUSED) {
                s32 movement_flags;

                movement_flags = status->flags14;

                if (!(movement_flags & ACTOR_CONFUSION_ROLLED)) {
                    status->flags14 = movement_flags | ACTOR_CONFUSION_ROLLED;
                    status->facing += (generate_random_value() & 7) << 9;
                }
            }
            if ((s16)try_begin_action_on_tile_ahead(body, position, sprite_in, status) != 0) {
                return;
            }
            start_actor_directional_animation(body, position, sprite_in, status);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            ActorRecord *active_actor;
            s32 direction;

            direction = get_rounded_facing_and_rounding_flag(
                sprite_in->tile_x, sprite_in->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y,
                &direction_aux);
            active_actor = primary_actor_record;
            status->facing = direction;
            if (active_actor->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite_in, volcano_spell_direction_frames, update_volcano_turn_action);
                return;
            }
        }

        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(status);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite_in, volcano_spell_direction_frames, update_volcano_turn_action);
            return;

        case TURN_ACTION_MOVE:
        case TURN_ACTION_UNUSED:
        default:
            update_actor_targeting_and_movement(body, position, sprite_in, status);
            return;
        }
    } else if (!(status->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 record_index = tile_record;

        if ((record_index < 0) || !(dungeon_rooms[record_index].flags & ROOM_HOLY_BEAM)) {
            if (!(status->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(sprite_in->tile_x,
                        sprite_in->tile_y, reference_tile_object.tile_x,
                        reference_tile_object.tile_y) != 0) {
                    status->facing = get_rounded_facing_and_rounding_flag(
                        sprite_in->tile_x, sprite_in->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &direction_aux);
                }
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite_in->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    anim_table = volcano_frame_set_1;
    if (sprite_in->frameTable == anim_table) {
        return;
    }

update_table:
    SELECT_VIEW_FRAMES(sprite_in, anim_table, status->facing);
}
#include "dungeon/monster/volcano.h"
#include "dungeon/item/actor_target.h"

/* Chooses a clear step or attack, records the actor's path, and updates occupied tiles and movement
 * counts. */
void update_actor_targeting_and_movement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *tile, ActorRecord *actor) {
    DungeonGlobalStatus *state = &g_dungeon_status;
    s32 actor_flags;
    s32 base_angle;
    s32 random_turn;
    s16 limit_turn;
    s16 turn_index;
    s16 angle;
    u16 state_flags;
    ActorRecord *target_record;
    SpriteFrameState *target_tile;
    state_flags = state->flags;
    limit_turn = 0;
    if ((state_flags & TURN_ACTORS_DONE) || (s8)actor->movement_queue_state >= 0) {
        if (actor->ai_mode >= 2 || begin_actor_directional_attack(body, position, tile, actor) == 0) {
            update_actor_status_and_mp(actor);

            return;
        }
        if (state->active_actor == actor) {
            actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }

        return;
    }
    if (!(state_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(tile, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            s32 actor_state;

            target_record = find_adjacent_actor(actor, tile->tile_x, tile->tile_y);
            if (target_record != 0) {
                target_tile = NODE_HEADER(target_record)->sprite;
                actor->facing = get_rounded_facing_and_rounding_flag(tile->tile_x, tile->tile_y,
                    target_tile->tile_x, target_tile->tile_y, &body->action_state_flags);
                actor->movement_queue_state &=
                    PATH_LENGTH_MASK;
                return;
            }
            actor_state = actor->flags14;
            base_angle = 0x80000000;
            if (actor_state >= 0) {
                actor_state = base_angle | actor_state;
                actor->flags14 = actor_state;

                random_turn = generate_random_value();
                actor->facing = (actor->facing + ((random_turn & 7) << 9));
            }
        }
        else {
            if (probe_directional_neighbor(actor, tile->tile_x, tile->tile_y, actor->facing) != 0) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    }
    else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (!(actor_flags & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(tile, body->route_room, actor, &body->action_state_flags);
            }
            else {
                u16 next_angle;
                s32 direction = actor->approach_direction;
                s32 player_angle = primary_actor_record->facing;
                s32 direction_offset;
                s32 target_x;
                s32 target_y;
                direction += player_angle >> DIRECTION_SHIFT;
                direction_offset = direction & DIRECTION_MASK;
                target_x = reference_tile_object.tile_x + (u16)dir_step_x[direction_offset];
                target_y = reference_tile_object.tile_y + (u16)dir_step_y[direction_offset];
                if ((tile->tile_x == (u16) target_x) && (tile->tile_y == (u16) target_y)) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
                next_angle = get_rounded_facing_and_rounding_flag(tile->tile_x, tile->tile_y, target_x,
                    target_y, &body->action_state_flags);
                actor->facing = next_angle;
                if (check_movement_clearance_and_height(next_angle, tile, actor, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    SpriteFrameState *retry_goal = &reference_tile_object;
                    actor->facing = get_rounded_facing_and_rounding_flag(tile->tile_x, tile->tile_y,
                        retry_goal->tile_x, retry_goal->tile_y, &body->action_state_flags);
                }
                if (test_neighbor_position_relation(tile->tile_x, tile->tile_y, reference_tile_object.tile_x,
                    reference_tile_object.tile_y) != 0) {
                    limit_turn = 1;
                }
            }
        }
    }
    else {
        s8 tile_kind = tile->room_index;
        if ((tile_kind >= 0) && (dungeon_rooms[tile_kind].flags & ROOM_HOLY_BEAM)) {
            select_actor_route_target(tile, body->route_room, actor, &body->action_state_flags);
        }
        else {
            if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
                target_record = probe_directional_neighbor(actor, tile->tile_x, tile->tile_y, actor->facing);
                if (target_record != 0) {
                    if (target_record->flags1C & ACTOR_PLAYER_SIDE) {
                        if (get_actor_height_difference(target_record, actor) < 0x81) {
                            if (check_diagonal_side_height((actor->facing >> DIRECTION_SHIFT) & 0xFFFF, tile->tile_x,
                                tile->tile_y, actor->ground_height - HEIGHT_STEP) != 0) {
                                actor->movement_queue_state &= PATH_LENGTH_MASK;
                                return;
                            }
                        }
                    }
                }
            }
            if (!(actor->flags1C & ACTOR_PLAYER_AWARE)) {
                select_actor_route_target(tile, body->route_room, actor, &body->action_state_flags);
            }
            else {
                u16 *angle_flags = &body->action_state_flags;
                actor->facing = get_rounded_facing_and_rounding_flag(tile->tile_x, tile->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, angle_flags);
                if (test_neighbor_position_relation(tile->tile_x, tile->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    if (get_actor_height_difference(primary_actor_record, actor) < 0x81) {
                        if (check_diagonal_side_height((actor->facing >> DIRECTION_SHIFT) & 0xFFFF, tile->tile_x,
                            tile->tile_y, actor->ground_height - HEIGHT_STEP) != 0) {
                            actor->movement_queue_state &= PATH_LENGTH_MASK;
                            return;
                        }
                    }
                }
            }
        }
    }

    turn_index = 0;
    for (; turn_index < 8; turn_index++) {
        base_angle = actor->facing;

        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            base_angle -= actor_turn_angle_offsets[turn_index];
            angle = base_angle;
        }
        else {
            base_angle += actor_turn_angle_offsets[turn_index];
            angle = base_angle;
        }
        if (check_movement_clearance_and_height(angle, tile, actor, HEIGHT_STEP) > MOVE_BLOCKED) {
            s32 direction;
            short *step_x;

            if (turn_index >= 3) {
                s32 turn_limited = limit_turn;
                if (turn_limited) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }
            actor->facing = angle;
            actor->path_x[actor->movement_queue_state & PATH_LENGTH_MASK] = tile->tile_x;
            actor->path_y[actor->movement_queue_state & PATH_LENGTH_MASK] = tile->tile_y;
            actor->movement_queue_state++;
            update_map_cell_flags_with_item_limit(tile->tile_x, tile->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE)
                ? (TILE_PLAYER_SIDE_COUNT_MASK) : (TILE_OTHER_SIDE_COUNT_MASK));
            direction = FACING_DIRECTION(actor->facing);
            step_x = dir_step_x;
            step_x += direction;
            tile->tile_x += *step_x;
            tile->tile_y += dir_step_y[direction];
            cycle_map_cell_flags(tile->tile_x, tile->tile_y, (actor->flags1C & ACTOR_PLAYER_SIDE)
                ? (TILE_PLAYER_SIDE_COUNT_MASK) : (TILE_OTHER_SIDE_COUNT_MASK));
            break;
        }
        if (turn_index == 0) {
            if (reference_tile_object.tile_x != tile->tile_x || reference_tile_object.tile_y != tile->tile_y) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;

                previous_node = primary_actor_record->previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (check_entity_relation(actor, previous_actor) != 0) {
                    return;
                }
            }
        }

    }
    if (turn_index >= 8) {
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        update_actor_status_and_mp(actor);
        return;
    }


    actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = tile->room_index;
    actor->pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor->pending_turn_updates == 0) {
        actor->movement_queue_state &= PATH_LENGTH_MASK;

        return;
    }
    turn_index = sample_terrain_surface_height(tile_center(tile->tile_x), tile_center(tile->tile_y),
        actor->ground_height - HEIGHT_STEP);
    if (turn_index < TERRAIN_NO_FLOOR) {
        actor->ground_height = turn_index;
    }


}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_actor_path_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *entity, ActorRecord *actor) {
    s32 tile_mask;
    s16 move_result;
    s16 direction;
    s16 x;
    s32 y;
    s32 step_count;
    u8 new_x;
    u8 new_y;

    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }
    if (actor->movement_queue_state <= actor->action_param) {
        return;
    }

    if (entity->frameTable != volcano_frame_set_3) {
        SELECT_VIEW_FRAMES(entity, volcano_frame_set_3, actor->facing);
    }

    x = entity->tile_x;
    y = entity->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, tile_mask);

    direction = get_rounded_facing_and_rounding_flag(
        x,
        y,
        actor->path_x[actor->action_param],
        actor->path_y[actor->action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(direction, entity, actor, HEIGHT_STEP);

    entity->tile_x =
        actor->path_x[actor->action_param];
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    entity->tile_y =
        actor->path_y[actor->action_param];
    actor->action_param++;

    new_x = entity->tile_x;
    new_y = entity->tile_y;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    cycle_map_cell_flags(new_x, new_y, tile_mask);
    actor->facing = direction;

    if (move_result == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST)
        && !(entity->flags & SPRITE_OFFSCREEN)) {
        set_actor_directional_animation(body, position, entity, actor);
        body->action_callback.handler = 0;
    } else {
        body->action_id = ACTOR_STATE_WALK;
        body->action_callback.handler = 0;
    }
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
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, and selects a camera-relative eight-way sprite entry
 * from volcano_hop_start_direction_frames.
 */
void set_actor_directional_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *display, ActorRecord *actor) {
    u8 *directionTable;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    directionTable = volcano_hop_start_direction_frames;
    SELECT_VIEW_FRAMES(display, directionTable, actor->facing);
}
#include "dungeon/monster/volcano.h"

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 begin_actor_directional_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    u8 *direction_table;
    ActorRecord *nearby_actor;
    s16 relative_height;
    u16 flags;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    nearby_actor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
        actor->facing);
    if (check_entity_interaction_compatibility(actor, nearby_actor) == 0) {
        return 0;
    }
    flags = g_dungeon_status.flags;
    if (flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
        if (flags & TURN_PLAYER_STEP) {
            return -1;
        }
    }
    relative_height = -get_actor_height_difference(nearby_actor, actor);
    if (relative_height < -0x3F || relative_height > 0x3F) {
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
        actor->accuracy = ACCURACY_NORMAL;
        actor->attack_bonus = 0;
        direction_table = volcano_frame_set_10;
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->facing);
        actor->pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        return 1;
    }
    return -1;
}
#include "dungeon/monster/volcano.h"

/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_actor_attack_after_status_check(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, volcano_frame_set_10, actor->facing);
            actor->accuracy = ACCURACY_NORMAL;
            actor->attack_bonus = 0;
            actor->pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        }
    }
}
#include "dungeon/monster/volcano.h"

/* Sparse views for fields not covered by the existing record types. */


/* Checks action availability, occupancy, and terrain ahead, then starts the directional action if allowed. */
s32 try_begin_action_on_tile_ahead(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 step_x;
    s32 update_flags;
    void *output;
    s16 next_x;   /* never assigned: read only in the decision-46 dead arm below */
    s16 next_y;
    u16 result = 0;
    u16 flags;
    s32 direction;
    u16 base_x;
    u16 base_y;
    s16 x;
    s16 y;
    short *y_delta;
    short *x_delta;
    short *x_steps;
    s16 height;
    s32 step_y;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    flags = g_dungeon_status.flags;
    if (flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
        if (flags & TURN_PLAYER_STEP) {
            return -1;
        }
    }

    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    output = NODE_HEADER(actor);
    apply_camera_offset_and_select_target(output, source_pos, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    base_x = sprite->tile_x;
    base_y = sprite->tile_y;
    x = base_x;
    y = base_y;
    direction = FACING_DIRECTION(actor->facing);
    if (check_layer_offset_height(tile_origin(x), tile_origin(y), actor->ground_height, direction << DIRECTION_SHIFT) != 0) {
return_tail:
        return result;
    }

    x_steps = dir_step_x;
    x_delta = x_steps + direction;
    y_delta = dir_step_y + direction;
    step_x = (u16)*x_delta;
    step_y = (u16)*y_delta;
    if (find_eligible_entry_at_coordinates(actor, (base_x + step_x) & 0xffff,
                      (base_y + step_y) & 0xffff) != 0) {
        goto return_tail;
    }

    if (increment_bounded_counter() == 0) {
        return result;
    }

    height = sample_terrain_surface_height(tile_center(x + *x_delta), tile_center(y + *y_delta),
                           actor->ground_height - HEIGHT_STEP);
    if (height > TERRAIN_NO_FLOOR) {
        return result;
    }
    if ((s16)(height - actor->ground_height) < -0x3f) {
        return result;
    }
    body->action_phase = 0;
    body->action_callback.handler = 0;
    body->action_id = VOLCANO_STATE_CREATE_ROCK;
    SELECT_VIEW_FRAMES(sprite, volcano_frame_set_9, actor->facing);
    advance_status_timers(actor);
    /* result is never reassigned, so this test leaves no code. It still affects where next_x and next_y are
     * kept, so it is needed. The original shows only the shape of the branch body, which is a guess. */
    /* BYTES: this branch leaves no code but is needed to match; its body is a guess. */
    if (result != 0) {
        x_delta += next_x;
        try_claim_dungeon_action_slot(next_y + *x_delta);
    }
    update_flags = CAMERA_FOLLOW_DEPTH;
    step_y = CAMERA_FOLLOW_FRAMES;
    actor->pending_turn_updates--;
    select_nearby_target_and_initialize_slot(output, source_pos, step_y, update_flags);
    return 1;
}
#include "dungeon/monster/volcano.h"

/* Claims an action slot, starts the directional action animation, and advances status and turn counters. */
void start_actor_directional_animation(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            actor_state->action_id = VOLCANO_STATE_CREATE_ROCK_FAILED;
            actor_state->action_callback.handler = 0;
            actor_state->action_phase = 0;
            sprite->frameTable = &volcano_frame_set_9;
            select_sprite_entry(sprite,
                          volcano_frame_set_9[VIEW_DIRECTION(actor->facing)],
                          0);
            advance_status_timers(actor);
            actor->pending_turn_updates--;
        }
    }
}
#include "dungeon/monster/volcano.h"

/*
 * On completed tile movement, spends MP and advances status timers; resumes behavior and clears
 * the timer only after a positive signed floor-trap result. /
 */
void move_volcano_to_tile_and_check_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_volcano_turn_action;
            body->height_offset.value = 0;
        }
    }
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void update_actor_hop_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *actor, ActorRecord *actor_state)
{
    u16 facing_aux;
    s32 hop_frames;
    s32 actor_flags;
    s32 tile_origin_y;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!((actor->frame_index == 2 &&
               (actor->flags & SPRITE_ANIM_STEPPED)) ||
              (actor->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            break;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor_state->flags1C &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        hop_frames = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (hop_frames != 0) {
            motion->velocity_x.v =
                ((tile_origin(actor->tile_x) - ({ motion->x.w.i - TILE_SIZE / 2; })) << 16) / hop_frames;
            motion->velocity_y.v =
                ((tile_origin(actor->tile_y) - (tile_origin_y = motion->y.w.i - TILE_SIZE / 2)) << 16) /
                body->action_count;
            body->action_work.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 9;
        }

        body->height_offset.value += body->action_work.height;
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor_state->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fall through */
    case ACTOR_HOP_LAND:
        if (actor_state->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, actor->tile_x, actor->tile_y);
            SELECT_VIEW_FRAMES(actor, volcano_frame_set_1, actor_state->facing);
            body->action_phase++;
        }
        break;
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, actor->tile_x, actor->tile_y);
        spend_actor_mp(actor_state, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor_state);

        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }

        actor_flags = actor_state->flags1C;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor_state->action_flags & ACTOR_ACTION_PENDING) {
                actor_state->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else {
            if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                if (actor_flags & ACTOR_PLAYER_AWARE) {
                    actor_state->facing = get_rounded_facing_and_rounding_flag(
                        actor->tile_x, actor->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_aux);
                }
            }
        }

        if (check_actor_floor_trap(actor, actor_state) > 0) {
            body->action_callback.address = update_volcano_turn_action;
            on_actor_status_updated(actor_state);
        }
    }
}
#include "dungeon/monster/volcano.h"

/*
 * Resumes actor behavior after linked motion completes and the signed floor-trap check returns
 * positive.
 */
void update_linked_actor_motion_and_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.address = &update_volcano_turn_action;
    }
}
#include "dungeon/monster/volcano.h"

/* Times the attack animation and damage, spends MP, and restores normal actor movement and status. */
void resolve_actor_attack_damage(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_QUICK_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_QUICK_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_STRIKE:
        if ((sprite->frame_index == 7) &&
            (sprite->flags & SPRITE_ANIM_STEPPED)) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }
        if (((sprite->frame_index == 9) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            body->action_phase++;
        } else {
            return;
        }
                        /* fall through */

    case ACTOR_QUICK_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_volcano_turn_action;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        advance_status_timers(actor);
        break;

    default:
        break;
    }
}
#include "dungeon/monster/volcano.h"

/* Starts a targeted spell and linked effect, then restores movement and status after loading and
 * animation. */
void update_actor_spell_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 use_player_target;
    u8 *action_entry;
    u8 phase;
    SpriteFrameState *target_position;
    ActorRecord *target_link;

    phase = body->action_phase;
    use_player_target = 0;
    switch (phase) {                              /* switch 1; irregular */
    case ACTOR_SPELL_CAST:                                         /* switch 1 */
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3: use_player_target = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3: action_entry = &actor->abilities[2].id; break;
            case TURN_ACTION_COMBINED_2: use_player_target = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2: action_entry = &actor->abilities[1].id; break;
            case TURN_ACTION_COMBINED_1: use_player_target = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1: action_entry = &actor->abilities[0].id; break;
            default: action_entry = 0; break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3: action_entry = &actor->abilities[2].id; break;
            case TURN_ACTION_ABILITY_2: action_entry = &actor->abilities[1].id; break;
            case TURN_ACTION_ABILITY_1: action_entry = &actor->abilities[0].id; break;
            default: action_entry = 0; break;
            }
        }
        if (*action_entry != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (use_player_target != 0) {
                target_link = primary_actor_record;
                actor->target = target_link;
                target_position = NODE_HEADER(target_link)->sprite;
                actor->target_tile_x = target_position->tile_x;
                actor->target_tile_y = target_position->tile_y;
            } else if (item_action_definitions[*action_entry].kind == SPELL_AIM_TARGET) {
                target_link = actor->target;
                if (target_link != NULL) {
                    target_position = NODE_HEADER(target_link)->sprite;
                    actor->target_tile_x = target_position->tile_x;
                    actor->target_tile_y = target_position->tile_y;
                }
            } else {
                actor->target = scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y, actor->facing, SPELL_CAST_SCAN_TILES);
                actor->target_tile_x = abs(actor->target_tile_x);
                actor->target_tile_y = abs(actor->target_tile_y);
            }
            if (create_actor_spell_effect(actor, action_entry, use_player_target, &body->action_state_flags) != 0) {
                create_actor_linked_effect(actor);
                body->action_phase++;
                return;
            }
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = update_volcano_turn_action;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    case ACTOR_SPELL_WAIT_CD:                                         /* switch 1 */
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_SPELL_FINISH:                                         /* switch 1 */
        if (((sprite->frame_index == 3) && (sprite->flags & SPRITE_ANIM_STEPPED)) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 1;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != volcano_frame_set_1) {
                SELECT_VIEW_FRAMES(sprite, volcano_frame_set_1, actor->facing);
            }
            if (g_dungeon_status.active_actor == 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                body->action_callback.handler = update_volcano_turn_action;
                advance_status_timers(actor);
                actor->target_tile_x = actor->target_tile_y = 0;
                actor->pending_turn_updates--;
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                play_sound_if_enabled(AUDIO_FADE_CD_FAST);
            }
        }
        break;
    }
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Applies a value change and damped motion, then returns the actor to its tile and restores movement. */
void dampen_actor_movement_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *tile_state, ActorRecord *entity)
{
    s16 timer;
    s32 tracked_entity;
    s32 velocity_x;
    s32 velocity_y;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(entity->movement_facing)] << 19;
        motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(entity->movement_facing)] << 19;
        body->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, tile_state, volcano_frame_set_8);
            return;
        }
        if (tile_state->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        body->action_timer = timer;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        velocity_x = motion->velocity_x.v;
        motion->velocity_x.v = velocity_x - velocity_x / 4;
        velocity_y = motion->velocity_y.v;
        motion->velocity_y.v = velocity_y - velocity_y / 4;
        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (tile_state->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
            return;
        }
        if (entity->hp != 0) {
            body->action_timer = 8;
            body->action_phase++;
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        begin_actor_display_action(body, motion, tile_state, volcano_frame_set_8);
        return;

    case ACTOR_RECOIL_SETTLE:
        timer = body->action_timer;
        if (timer > 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(tile_state->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v =
                ((target_x - current_x) << 16) / timer;
            target_y = tile_origin(tile_state->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((target_y - current_y) << 16) / body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        if ((tile_state->flags & SPRITE_ANIM_DONE) &&
            entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, tile_state, volcano_frame_set_8);
            return;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, tile_state->tile_x, tile_state->tile_y);

            tracked_entity = (s32)g_dungeon_status.pending_display_owner;
            if (tracked_entity == (s32)NODE_HEADER(entity)) {
                g_dungeon_status.pending_display_owner = tracked_entity & ~DISPLAY_OWNER_BUSY;
            }
            body->action_callback.address = update_volcano_turn_action;
            return;
        }

    default:
        return;
    }
}
#include "dungeon/monster/volcano.h"

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_volcano(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    update_actor_defeat_removal(body, position, render_state, entity);
}
#include "dungeon/monster/volcano.h"

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void shrink_hopping_volcano(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, motion, sprite, actor);
}
#include "dungeon/monster/volcano.h"

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void advance_volcano_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *actor) {
    advance_actor_removal(body, position, source, actor);
}

#include "dungeon/monster/volcano.h"

/*
 * Runs update_actor_hop_and_grow and installs update_volcano_turn_action when it
 * returns nonzero.
 */
void finish_volcano_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, sprite, actor) != 0) body->action_callback.handler = update_volcano_turn_action;
}
#include "dungeon/monster/volcano.h"

/* Processes actor status while waiting for an effect to clear, then restores the normal animation and
 * movement. */
void update_sleeping_monster_and_resume_at_once(ActorRecord *body, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity) {
    void *saved_context;
    u8 *direction_anims_2;

    saved_context = context;
#define context saved_context
#define sprite sprite

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *direction_anims;

            direction_anims = volcano_frame_set_2;
            SELECT_VIEW_FRAMES(sprite, direction_anims, entity->facing);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_phase++;
        }
        return;
    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
            s32 entity_flags;

            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }

            if ((entity->hp_delta != 0) &&
                (begin_ready_actor_directional_action(body, context, sprite, 0) != 0)) {
                return;
            }

            if (entity->mp == 0) {
                if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                advance_actor_pending_action(body, context, sprite, entity);
                return;
            }

            if (has_pending_actor_or_turn_action(entity) != 0) {
                return;
            }

            entity_flags = entity->flags1C;
            if (entity_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, context, sprite, entity);
                return;
            }

            if (entity_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, context, sprite, entity);
                update_actor_landing_and_trap(body, context, sprite, entity);
                return;
            }

            if (entity->pending_turn_updates == 0) {
                return;
            }

            if (has_pending_actor_or_turn_action(entity) != 0) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;

                previous_node = primary_actor_record->previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (check_entity_relation(entity,
                        previous_actor) != 0) {
                    return;
                }
            }

            update_actor_status_and_mp(entity);
            on_actor_status_updated(entity);

            if (get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin;
                s8 coordinate;

                origin = &reference_tile_object;
                coordinate = sprite->room_index;
                if ((((coordinate == origin->room_index) &&
                            (coordinate >= 0)) ||
                     (get_tile_chebyshev_distance(origin, sprite) < 2)) &&
                    ((generate_random_value() & 7) == 0)) {
                    clear_slots_of_type(entity, STATUS_SLEEP);
                }
            }

            if (get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
                return;
            }
        }

        direction_anims_2 = volcano_frame_set_1;
        SELECT_VIEW_FRAMES(sprite, direction_anims_2, entity->facing);
        entity->flags1C &= ~ACTOR_ASLEEP;
        body->action_callback.address = update_volcano_turn_action;
    }
}
#include "dungeon/monster/volcano.h"

/* Sparse views for fields not covered by the existing record types. */


/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_for_monster_mp_and_resume_at_once(ActorRecord *body, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = volcano_frame_set_2;
        SELECT_VIEW_FRAMES(sprite, direction_anims, actor->facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
        if (actor->mp != 0) {
            SELECT_VIEW_FRAMES(sprite, volcano_frame_set_1, actor->facing);
            body->action_callback.address = update_volcano_turn_action;
            actor->flags1C &= ~ACTOR_ASLEEP;
            return;
        }
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, context, sprite, 0) != 0) {
                return;
            }
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, context, sprite, actor);
            return;
        }
        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, context, sprite, actor);
            update_actor_landing_and_trap(body, context, sprite, actor);
            return;
        }
        if (actor->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->mp == 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, volcano_frame_set_1, actor->facing);
        body->action_callback.address = update_volcano_turn_action;
        actor->flags1C &= ~ACTOR_ASLEEP;
    }
}
#include "dungeon/monster/volcano.h"

/*
 * Resumes behavior after parent motion and a positive signed floor-trap result; during motion,
 * restores volcano_frame_set_3 when the alternate frames are active and actor flags 0x208 are
 * clear.
 */
void update_actor_landing_and_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_transform_from_parent(body, motion, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_volcano_turn_action;
    } else if (sprite->frameTable == volcano_frame_set_2 && !(actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, volcano_frame_set_3, actor->facing);
    }
}
#include "dungeon/monster/volcano.h"

/*
 * Resumes actor behavior after thrown travel completes and the signed floor-trap check returns
 * positive.
 */
void update_thrown_actor_and_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.address = &update_volcano_turn_action;
    }
}
#include "dungeon/monster/volcano.h"

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_volcano_turn_action
 * when it returns nonzero.
 */
void finish_volcano_terrain_interpolation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor) != 0) body->action_callback.handler = update_volcano_turn_action;
}
#include "dungeon/monster/volcano.h"

/*
 * Runs update_actor_random_warp and installs update_volcano_turn_action when
 * it returns nonzero.
 */
void update_volcano_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, sprite, actor) != 0) body->action_callback.handler = update_volcano_turn_action;
}
#include "dungeon/monster/volcano.h"

/*
 * Runs update_actor_fade_in and installs update_volcano_turn_action when it
 * returns nonzero.
 */
void finish_volcano_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, sprite) != 0) body->action_callback.handler = update_volcano_turn_action;
}
#include "dungeon/monster/volcano.h"

/*
 * Runs resolve_actor_floor_trap_once and installs update_volcano_turn_action
 * when it returns positive.
 */
void finish_volcano_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, sprite, actor) > 0) body->action_callback.handler = update_volcano_turn_action;
}
#include "dungeon/monster/volcano.h"

/*
 * Once the monster stands on the floor, gives control back to its turn handler. Does the same as finish_monster_fall
 * of other monsters: that one tests the result for > 0, this one for != 0, and it is never negative.
 */
void finish_monster_fall_on_nonzero(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (propagate_actor_action_flag(body, motion, sprite, actor) != 0) body->action_callback.handler = update_volcano_turn_action;
}
#include "dungeon/monster/volcano.h"

/* Displays directional effects, creates an actor on the tile ahead, initializes its stats, and spends MP. */
void advance_actor_state_with_child(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *creature)
{
    switch (actor->action_phase) {
    case VOLCANO_SUMMON_BEGIN:
    {
        u16 entity_flags = sprite->flags;

        if (entity_flags & SPRITE_OFFSCREEN) {
            sprite->flags = entity_flags | SPRITE_ANIM_DONE;
            actor->action_phase = VOLCANO_SUMMON_FINISH;
            return;
        }
        actor->action_phase = VOLCANO_SUMMON_CALL;
    }
                        /* fall through */
    case VOLCANO_SUMMON_CALL:
        if (((sprite->frame_index == 8) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            display_formatted_actor_message(creature);
            play_sound_if_enabled(0x80C);
            create_four_gray_sprite_effects(actor, context, sprite);
            actor->action_data.address = create_gray_sprite_ahead(actor, context, sprite);
            actor->action_phase++;
        }
        return;

    case VOLCANO_SUMMON_FINISH:
    {
        s16 object_value;
        s32 value_total;
        s32 value_bonus;
        u32 offset_index;
        u32 direction_bits;
        short *x_offsets;
        u32 object_flag;
        s32 global_flags;
        s16 spawn_height;
        u16 creature_height;
        s32 world_x;
        s16 *x_offset;
        s16 *y_offset;
        ObjectNodeHeader *gray_sprite_node;
        ActorRecord *object;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        gray_sprite_node = actor->action_data.address;
        gray_sprite_node->flags |= NODE_REMOVE;

        global_flags = object_flag_block.flags;
        direction_bits = creature->facing >> 8;
        creature_height = creature->ground_height;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;

        offset_index = (direction_bits >> 1) & DIRECTION_MASK;
        x_offsets = dir_step_x;
        x_offset = x_offsets + offset_index;
        world_x = tile_origin(sprite->tile_x + *x_offset);
        y_offset = &dir_step_y[offset_index];
        spawn_height = sample_terrain_surface_height(world_x, tile_origin(sprite->tile_y + *y_offset),
            creature_height - HEIGHT_STEP);

        if (creature->ground_height < spawn_height) {
            spawn_height = creature->ground_height;
        }

        object_flag = creature->flags1C & ACTOR_PLAYER_SIDE;
        object = create_actor_with_tile_flags(
            object_flag != 0,
            (s16)(sprite->tile_x + *x_offset),
            (s16)(sprite->tile_y + *y_offset),
            spawn_height);
        func_80042640(object, 0x36);

        value_bonus = (creature->level * 2) + (generate_random_value() & 3);
        value_total = object->max_hp + value_bonus;
        object_value = value_total;
        if (value_total >= 0x100) {
            object_value = 0xFF;
        }
        object->hp = object_value;
        object->max_hp = object_value;

        spend_actor_mp(creature, MP_POINTS(4));
        set_record_integer_tile_center(context, sprite->tile_x,
                      sprite->tile_y);
        actor->action_callback.address = update_volcano_turn_action;
        g_dungeon_status.active_actor = 0;
        creature->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }
    }
}
#include "dungeon/monster/volcano.h"

/* Displays the action message and directional effects, then spends MP and restores movement after
 * animation. */
void advance_actor_state_when_allowed(ActorRecord *body, ObjectPosition *position, SpriteFrameState *action, ActorRecord *entity) {
    u16 flags;

    switch (body->action_phase) {
    case VOLCANO_SUMMON_BEGIN:
        flags = action->flags;
        if (flags & SPRITE_OFFSCREEN) {
            action->flags = flags | SPRITE_ANIM_DONE;
            body->action_phase = VOLCANO_SUMMON_FINISH;
            return;
        }
        body->action_phase = VOLCANO_SUMMON_CALL;

    /* fallthrough */
    case VOLCANO_SUMMON_CALL:
        if (!((action->frame_index == 8) &&
              (action->flags & SPRITE_ANIM_STEPPED)) &&
            !(action->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        display_entity_action_message(entity);
        play_sound_if_enabled(0x80C);
        create_four_gray_sprite_effects(body, position, action);
        body->action_phase++;
        return;

    case VOLCANO_SUMMON_FINISH:
        if (action->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(entity, MP_POINTS(4));
            set_record_integer_tile_center(position, action->tile_x, action->tile_y);
            body->action_callback.handler = update_volcano_turn_action;
            g_dungeon_status.active_actor = 0;
            entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }

        return;
    }
}
#include "dungeon/monster/volcano.h"

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 select_actor_relation_state(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = relink_entity_and_clear_high_flag(position, secondary_context, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_move != 0) {
        update_actor_targeting_and_movement(entity, position, secondary_context, entity);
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
        update_actor_targeting_and_movement(entity, position, secondary_context, entity);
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
#include "dungeon/monster/volcano.h"

/* Grows and animates the sprite, damps horizontal motion, accelerates vertically, and removes finished
 * effects. */
void update_gray_sprite_burst_effect(void *state_data, ObjectPosition *motion, SpriteFrameState *object) {
    advance_sprite_animation_and_textures(object);
    if (object->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(state_data);
        return;
    }

    object->scale_y += 0x200;
    object->scale_x = object->scale_y;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v -= 20000;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Creates four gray sprite effects with randomized rotation and motion along the actor's facing. */
void create_four_gray_sprite_effects(ActorRecord *actor, ObjectPosition *source_position, SpriteFrameState *source_sprite) {
    SVECTOR offset;
    s32 effect_index;
    ActorRecord *owner;
    void *effect_data;
    SpriteFrameState *origin;
    void *render_config;
    SpriteFrameState *render_data;
    ObjectPosition *motion;
    ObjectNodeHeader *effect;

    origin = source_sprite;
    offset.vz = 0;
    offset.vy = 0;
    offset.vx = 0;
    owner = actor;
    resolve_record_orientation_or_fallback(origin->source, origin, &offset, 0);
    effect_data = update_gray_sprite_burst_effect;
    for (effect_index = 0; effect_index < 4; effect_index++) {
        effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != 0) {
            render_config = &secondary_sprite;
            render_data = effect->sprite;
            effect->update_callback = effect_data;
            render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = 0x60;
            render_data->flags = set_flags(render_data->flags, 0xC);
            render_data->tpage_abr = set_flags(render_data->tpage_abr, 0x20);
            select_record_entry_and_value(render_data, render_config, 0);
            advance_sprite_animation_and_textures(render_data);
            render_data->angle_z = rand() % 0x1000;
            render_data->scale_x = render_data->scale_y = ONE;
            register_node(effect, project_sprite_chain);
            motion = effect->position;
            *motion = *source_position;
            motion->x.w.i = offset_coord(motion->x.w.i, offset.vx);
            motion->y.w.i = offset_coord(motion->y.w.i, offset.vy);
            motion->z.w.i = offset_coord(motion->z.w.i, offset.vz);
            motion->velocity_x.v = (rcos(owner->facing) >> 4) << 0xB;
            motion->velocity_y.v = (rsin(owner->facing) >> 4) << 0xB;
            motion->velocity_z.v = 0x9C40;
        }
    }
}

/* Copies the supplied motion state and offsets four gray sprite effects around the source. */
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/*
 * Increments the 16-bit counter and, while its signed value is below nine, adds 0x100 to Y scale
 * and copies it to X scale. Advances sprite animation each update.
 */
void update_growing_gray_sprite_effect(GrowingGraySpriteBody *body, ObjectPosition *unused_position, SpriteFrameState *record) {
    u16 field_value;

    body->counter++;
    if (body->counter < 9) {
        field_value = record->scale_y + 0x100;
        record->scale_x = record->scale_y = field_value;
    }
    advance_sprite_animation_and_textures(record);
}
#include "dungeon/monster/volcano.h"
#include "shared/sprite_frame_state.h"

/* Creates a growing gray sprite on the tile ahead and limits its height to the terrain surface. */
ObjectNodeHeader *create_gray_sprite_ahead(ActorRecord *actor, ObjectPosition *initial_position, SpriteFrameState *source_sprite) {
    SpriteFrameState *sprite;
    ObjectPosition *position;
    GrowingGraySpriteBody *effect_state;
    ObjectNodeHeader *effect;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        s32 world_y;
        s32 direction_offset;
        s32 height_limit;
        s32 world_x;

        effect_state = NODE_BODY(effect);
        effect->update_callback = update_growing_gray_sprite_effect;
        effect_state->counter = 0;
        effect_state->direction = FACING_DIRECTION(actor->facing);
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(0, 505);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, &wall_of_ice_sprite_sources, 0);
        advance_sprite_animation_and_textures(sprite);
        sprite->scale_x = sprite->scale_y = ONE / 2;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        *position = *initial_position;

        direction_offset = effect_state->direction;
        world_x = ((source_sprite->tile_x + (u16)dir_step_x[direction_offset]) << 0x10) >> 0xA;
        world_y = ((source_sprite->tile_y + (u16)dir_step_y[direction_offset]) << 0x10) >> 0xA;
        position->x.w.i = world_x + TILE_SIZE / 2;
        position->y.w.i = world_y + TILE_SIZE / 2;
        height_limit = sample_terrain_surface_height(world_x, world_y, actor->ground_height - HEIGHT_STEP) << 0x10;
        if (height_limit < position->z.v) {
            position->z.v = height_limit;
        }
        return effect;
    }
    return 0;
}

/* Copies the motion state and places a gray sprite on the tile ahead of the actor. */
#include "dungeon/monster/volcano.h"

/*
 * Appends the entity text and expanded volcano_rock_spawn_suffix_text message to an unused text buffer, terminates it,
 * and displays it with fullwidth adjustment.
 */
void display_formatted_actor_message(ActorRecord *actor) {
    s8 *message;
    s8 *cursor;

    cursor = get_unused_text_buffer();
    message = cursor;
    cursor = append_entity_display_text(actor, cursor);
    cursor = expand_text_control_codes(volcano_rock_spawn_suffix_text, cursor);
    clear_byte_and_advance(cursor);
    display_text_with_fullwidth_adjustment(message);
}

#include "dungeon/monster/volcano.h"

/*
 * Appends the entity display text to an unused buffer, expands the volcano_action_suffix_text message after it,
 * terminates the text, and displays it with fullwidth adjustment.
 */
void display_entity_action_message(ActorRecord *actor) {
    s8 *message;
    s8 *cursor;

    cursor = get_unused_text_buffer();
    message = cursor;
    cursor = append_entity_display_text(actor, cursor);
    cursor = expand_text_control_codes(volcano_action_suffix_text, cursor);
    clear_byte_and_advance(cursor);
    display_text_with_fullwidth_adjustment(message);
}
