#include "dungeon/monster/sentinel_sprite.h"
#include "engine/graphics/sprite_animation.h"
#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/callback.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Dragon actor spawning, movement, attacks, and status animation callbacks. */
#include "dungeon/monster/dragon.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "shared/tile_object.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile.h"

void * (*const resource03_slot0_entry0)(s16 kind_flags, s16 byte_24, s16 byte_25, s16 value_0a) = spawn_dragon;
void (*const resource03_slot0_entry1)(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part) = update_dragon_motion_and_facing;

/* Creates a Dragon actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
void *spawn_dragon(s16 kind_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    ActorRecord *actor;
    s32 primary_bits;
    s32 secondary_flags;
    s8 saved_tile_x;
    s8 saved_tile_y;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_dragon_motion_and_facing;
        work->species = MONSTER_DRAGON;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = kind_flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->frameTable = dragon_direction_frames;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            primary_bits = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            secondary_flags = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = primary_bits;
            work->flags1C = secondary_flags;
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((kind_flags & ~3) == 0) {
            if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    work->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                  (generate_random_value() & 0x3F) | 0x20);
                    part_b->frameTable = dragon_alt_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, kind_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_dragon_actions;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_dragon_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part)
{
    ActorActionHandler update_callback;
    ActorRecord *entity_base = entity;
    s16 old_state;
    s32 state_or_direction;
    s16 direction_index;
    s16 direction_copy;
    void *call_entity;
    void *call_motion;
    void *call_part;
    void *call_self;
    ActorActionHandler callback;
    s16 ground_height;
    s16 base_height;
    s32 entity_flags;
    u16 part_flags;
    u16 new_part_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = entity->action_callback.handler;
        if (callback == dispatch_dragon_actions) {
            call_self = entity;
            callback(call_self, motion, part, call_self);
            return;
        }
        entity->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    call_entity = entity;
    call_motion = motion;
    call_part = part;
    old_state = entity->pending_turn_updates;
    call_self = entity;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_part, call_self) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != 0) {
        update_callback(entity, motion, part, entity);
    }
    dragon_callbacks[entity->action_id](entity, motion, part, entity);

    if (old_state != entity->pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, part, entity);
    }

    part_flags = part->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        state_or_direction = VIEW_DIRECTION(entity->facing);
        direction_index = state_or_direction;
        direction_copy = state_or_direction;
        if (entity->sprite_direction != direction_copy) {
            if (part->frameTable != 0) {
                u8 *facing_frames = part->frameTable;
                select_indirect_table_entry(part,
                              facing_frames[direction_copy],
                              part->frame_index);
            }
            entity->sprite_direction = state_or_direction;
        }

        if (dir_sprite_flag[direction_index] != 0) {
            part->flags |= SPRITE_FLIP_X;
        } else {
            part->flags &= ~SPRITE_FLIP_X;
        }
        if (!(entity_base->flags1C & ACTOR_PARALYZED)) {
            if (!(part->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(part);
            }
        } else {
            part->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        apply_monster_koyaw_data(entity_base->flags1C, &part->color);
    } else {
        if (part_flags & SPRITE_ANIM_PAUSED) {
            new_part_flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            new_part_flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        part->flags = new_part_flags;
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
        ground_height = (sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                               entity_base->ground_height - HEIGHT_STEP));
        if (ground_height < TERRAIN_NO_FLOOR) {
            base_height = entity_base->ground_height;
            if (entity->height_offset.parts.high + base_height < ground_height) {
                entity_base->flags1C &= ~ACTOR_GROUNDED;
            } else if (ground_height >= base_height) {
                entity->height_offset.value = 0;
                motion->velocity_z.v = 0;
                entity_base->flags1C |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
            } else {
                motion->velocity_z.v = 0;
                entity_base->flags1C |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
                entity->height_offset.parts.high = ground_height - entity_base->ground_height;
            }

            entity_flags = entity_base->flags1C;
            if (entity_flags & ACTOR_REFRESH_GROUND) {
                entity_base->flags1C = entity_flags & ~ACTOR_REFRESH_GROUND;
                ground_height = (sample_terrain_surface_height(tile_center(part->tile_x), tile_center(part->tile_y),
                    entity_base->ground_height - HEIGHT_STEP));
                entity->height_offset.parts.high +=
                    entity_base->ground_height - ground_height;
                entity_base->ground_height = ground_height;
            }
        } else {
            entity_base->flags1C &= ~ACTOR_GROUNDED;
        }
    } else {
        entity_base->flags1C &= ~ACTOR_GROUNDED;
    }

    motion->z.w.i = entity_base->ground_height + entity->height_offset.parts.high;
    part->flags |= SPRITE_UPDATED_THIS_FRAME;

}

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void dispatch_dragon_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_state) {
    u8 *anim_table;
    s8 room_id;
    u16 direction_flags;
    u32 initial_flags = g_dungeon_status.flags;

    if (initial_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_stored_entity_path(body, position, sprite, actor_state);
        return;
    }

    if (actor_state->mp == 0) {
        advance_actor_pending_action(body, position, sprite, actor_state);
        if (sprite->frameTable == dragon_alt_direction_frames) {
            return;
        }
        sprite->frameTable = dragon_reset_frames;
        select_sprite_entry(sprite,
            dragon_reset_frames[VIEW_DIRECTION(actor_state->facing)],
            0);
        return;
    }

    if (actor_state->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == dragon_alt_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor_state->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, position, sprite, dragon_reset_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor_state->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor_state);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            u8 control_state = ACTOR_STATE_NO_OP;

            anim_table = dragon_direction_frames;
            if (sprite->frameTable != anim_table) {
                sprite->frameTable = anim_table;
                select_sprite_entry(sprite,
                    anim_table[VIEW_DIRECTION(actor_state->facing)],
                    0);
            }
            body->action_id = control_state;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor_state->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, dragon_frame_set)) {
                return;
            }
        }

        if (actor_state->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor_state);
            update_dragon_parent_motion(body, position, sprite, actor_state);
            return;
        }

        if (can_entity_gain_level(actor_state) != 0) {
            process_selected_actor_record(body, position, sprite, actor_state);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (actor_state->pending_turn_updates > 0) {
        if (actor_state->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor_state);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y)) {
            choose_dragon_move(body, position, sprite, actor_state);
            return;
        }
        if (!(actor_state->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(actor_state,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_dragon_path(body, position, sprite, 0) == 0) {
                return;
            }
            actor_state->action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(actor_state->action_flags & ACTOR_ACTION_PENDING)) {
                choose_dragon_move(body, position, sprite, actor_state);
                return;
            }
        }

        switch (actor_state->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_dragon_attack(body, position, sprite, actor_state) == 0) {
                begin_dragon_attack(body, position, sprite, actor_state);
                return;
            }
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            {
                ActorRecord *player_controller;
                s32 direction;

                direction = get_rounded_facing_and_rounding_flag(sprite->tile_x,sprite->tile_y,reference_tile_object.tile_x,reference_tile_object.tile_y,
                    &direction_flags);
                player_controller = primary_actor_record;
                actor_state->facing = direction;
                if (player_controller->action_id != ACTOR_STATE_ATTACK) {
                    update_actor_status_and_mp(actor_state);
                    return;
                }
                begin_actor_spell_action(body, position, sprite, dragon_spell_direction_frames, dispatch_dragon_actions);
                return;
            }
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor_state);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, dragon_spell_direction_frames, dispatch_dragon_actions);
            return;
        default:
            break;
        }

        choose_dragon_move(body, position, sprite, actor_state);
        return;
    } else if (!(actor_state->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) || !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor_state->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(sprite->tile_x,
                    sprite->tile_y, reference_tile_object.tile_x,
                    reference_tile_object.tile_y) != 0) {
                    actor_state->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,sprite->tile_y,reference_tile_object.tile_x,reference_tile_object.tile_y,
                        &direction_flags);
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
    anim_table = dragon_direction_frames;
    if (sprite->frameTable == anim_table) {
        return;
    }
    sprite->frameTable = anim_table;
    select_sprite_entry(sprite,
        anim_table[VIEW_DIRECTION(actor_state->facing)],
        0);
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_stored_entity_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 next_x;
    s32 next_y;
    s32 step_count;
    s32 move_flags;
    s16 direction;
    s16 move_result;
    s16 x;
    s32 y;
    s32 control_flags;

    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }

    if (actor->movement_queue_state <= actor->action_param) {
        return;
    }

    if (sprite->frameTable != dragon_frame_set_5) {
        sprite->frameTable = dragon_frame_set_5;
        select_sprite_entry(
            sprite,
            dragon_frame_set_5[VIEW_DIRECTION(actor->facing)],
            0);
    }

    x = sprite->tile_x;
    y = sprite->tile_y;
    move_flags = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        move_flags = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, move_flags);

    direction = get_rounded_facing_and_rounding_flag(
        x,
        y,
        actor->path_x[actor->action_param],
        actor->path_y[actor->action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(direction, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->path_x[actor->action_param];
    move_flags = TILE_OTHER_SIDE_COUNT_MASK;
    sprite->tile_y =
        actor->path_y[actor->action_param];
    actor->action_param++;

    next_x = sprite->tile_x;
    next_y = sprite->tile_y;

    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        move_flags = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    cycle_map_cell_flags(next_x, next_y, move_flags);

    actor->facing = direction;
    if (move_result == MOVE_UP) {
        if (!(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_dragon_directional_animation(body, position, sprite, actor);
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
    } else {
        control_flags = body->action_state_flags;
        body->action_id = ACTOR_STATE_WALK;
        control_flags &= ~ACTION_NO_GRAVITY;
        body->action_state_flags = control_flags;
    }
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
void choose_dragon_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
            try_dragon_attack(body, position, sprite, actor_data) == 0) {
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
                if (check_movement_clearance_and_height(target_angle, sprite, actor_data,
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

        if (check_movement_clearance_and_height(trial_angle, sprite, actor_data, HEIGHT_STEP) > MOVE_BLOCKED) {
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

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, and selects a camera-relative eight-way sprite entry
 * from dragon_path_step_direction_frames.
 */
void begin_dragon_directional_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *directionTable;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    directionTable = dragon_path_step_direction_frames;
    sprite->frameTable = directionTable;
    select_sprite_entry(sprite, directionTable[VIEW_DIRECTION(actor->facing)], 0);
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_dragon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *neighbor;
    u16 status_flags;
    u8 actor_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    actor_flags = actor->movement_queue_state;
    actor_flags &= PATH_LENGTH_MASK;
    actor->movement_queue_state = actor_flags;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x,
                           sprite->tile_y, actor->facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return 0;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (status_flags & TURN_PLAYER_STEP)) {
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
        sprite->frameTable = dragon_direction_frames;
        select_sprite_entry(sprite, dragon_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        actor->pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        return 1;
    }
    return -1;
}

/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_dragon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            sprite->frameTable = dragon_direction_frames;
            select_sprite_entry(sprite, dragon_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            actor->pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
            actor->accuracy = 0x7C;
            actor->attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 relink_dragon_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = body;

    state_type = relink_entity_and_clear_high_flag(position, sprite, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_state_arg != 0) {
        choose_dragon_move(entity, position, sprite, entity);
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
        choose_dragon_move(entity, position, sprite, entity);
        result = 0;
        return result;
    case TURN_CHOICE_ACT:
        entity->movement_queue_state = entity->movement_queue_state & PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(entity) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->movement_queue_state = entity->movement_queue_state & PATH_LENGTH_MASK;
        if ((g_dungeon_status.flags & TURN_PLAYER_STEP) == 0) {
            result = 1;
            return result;
        }
        break;
    }
    result = 0;
    entity->action_flags = entity->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
    return result;
}

/*
 * On completed movement, spends MP and advances status timers, resuming monster dispatch only
 * after a positive signed floor-trap result. Clears both action halfwords under flag 0x80 during
 * movement or after an accepted trap check. /
 */
void finish_dragon_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_dragon_actions;
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.value = body->height_offset.parts.high = 0;
            }
        }
    } else {
        if (g_dungeon_status.flags & TURN_FAST) {
            body->height_offset.value = body->height_offset.parts.high = 0;
        }
    }
}

/* Jumps to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void complete_dragon_jump_to_destination(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 facing_distance;
    s32 frames_left;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->frameTable = dragon_frame_set_2;
        select_sprite_entry(
            sprite,
            dragon_frame_set_2[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        motion->velocity_z.v = -0xE0000;
        actor->flags1C &= ~ACTOR_GROUNDED;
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

            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            target_y = sprite->tile_y << 6;
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = ((target_y - current_y) << 16) /
                body->action_timer;
            body->action_work.height += motion->velocity_z.v;
            motion->velocity_z.v += 0x38000;
        }
        body->height_offset.value += body->action_work.height;
        if (body->action_timer < 2) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }

    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->frameTable = dragon_frame_set_3;
            select_sprite_entry(
                sprite,
                dragon_frame_set_3[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }
    /* fallthrough */
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        u32 count_unsigned;
        s32 count_signed;

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);

        count_signed = g_dungeon_status.activity_counts.parts.pending_movement_count;
        count_unsigned = (u16)g_dungeon_status.activity_counts.parts.pending_movement_count;

        if (count_signed != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count = count_unsigned - 1;
        }

        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {

                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_distance);
            }
        }

finish:
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_dragon_actions;
            on_actor_status_updated(actor);
        }
    }
}

/*
 * Runs update_linked_actor_motion and installs dispatch_dragon_actions only when it
 * succeeds and the signed floor-trap check returns positive.
 */
void finish_dragon_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.address = &dispatch_dragon_actions;
    }
}

/* Chooses an attack animation with an optional sprite effect, applies damage, spends MP, and restores
 * movement. */
void advance_dragon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    SentinelSpriteNode *allocated_effect;
    SentinelSpriteNode *effect = 0;
    SpriteFrameState *effect_sprite;
    ObjectPosition *effect_transform;

    body->action_timer--;
    switch (body->action_phase) {
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 0xFF;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite,actor->facing,1);
            return;
        }

        if (rand() & 3) {
            u8 *facing_frames;

            sprite->frameTable = dragon_frame_set_4;
            body->action_data.address = 0;
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite,
                facing_frames
                    [VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase = 3;
            return;
        }
        sprite->frameTable = dragon_frame_set_1;
        select_sprite_entry(sprite,
            dragon_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_phase++;
        return;

    case 1:
        if ((sprite->frame_index == 2) &&
            (sprite->flags & SPRITE_ANIM_STEPPED)) {
            allocated_effect = (SentinelSpriteNode *)allocate_list_node(0x112, &scene_object_list_anchor.next);
            body->action_data.address = allocated_effect;
            effect = allocated_effect;
            if (effect != 0) {
                struct SpriteBundle **sprite_link;
                s32 sprite_data;

                register_node(&effect->header, project_sprite_chain);
                effect->header.update_callback = effect_update_tag;
                effect_transform = effect->header.position;
                *effect_transform = *position;
                effect->body.removal_sentinel = 0;
                effect->body.facing = actor->facing;

                effect_sprite = effect->header.sprite;
                sprite_link = sprite->animation_resource;
                effect_sprite->scale_x = effect_sprite->scale_y = ONE;
                effect_sprite->animation_resource = sprite_link;
                effect_sprite->flags = sprite->flags;
                effect_sprite->clut = sprite->clut;
                sprite_data = sprite->color.word;
                effect_sprite->frameTable = dragon_attack_effect_direction_frames;
                effect_sprite->color.word = sprite_data;
                select_sprite_entry(effect_sprite,
                    dragon_attack_effect_direction_frames[VIEW_DIRECTION(actor->facing)],
                    0);
            }
        }

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = dragon_attack_during_effect_direction_frames;
        select_sprite_entry(sprite,
            dragon_attack_during_effect_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_phase++;
        return;

    case 2:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SentinelSpriteNode *active_effect;

            sprite->frameTable = dragon_frame_set_4;
            select_sprite_entry(sprite,
                dragon_frame_set_4[VIEW_DIRECTION(actor->facing)],
                0);
            active_effect = body->action_data.address;
            if (active_effect != 0) {
                active_effect->body.removal_sentinel = 0xFF;
                body->action_data.address = 0;
            }
            body->action_phase++;
        }

    /* fallthrough */
    case 3:
        if (((sprite->frame_index == 2) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(0x808);
            resolve_attack_damage_and_effects(actor, sprite,actor->facing,1);
            body->action_phase = 0xFF;
        }
        return;

    case 0xFF:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(position,sprite->tile_x,sprite->tile_y);
        spend_actor_mp(actor, 0x180);
        body->action_callback.handler = dispatch_dragon_actions;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }

        return;
    }
}

/* Starts a targeted spell with a two-row effect, then restores movement and status after the animation. */
void cast_dragon_targeted_spell(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor)
{
    u16 position[4];
    u8 *motion;
    s16 use_player_target;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    u8 *direction_table;

    use_player_target = 0;
    switch (body->action_phase) {
    case ACTOR_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                use_player_target = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                motion = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2:
                use_player_target = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                motion = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1:
                use_player_target = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                motion = &actor->abilities[0].id;
                break;
            default:
                motion = 0;
                break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                motion = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                motion = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                motion = &actor->abilities[0].id;
                break;
            default:
                motion = 0;
                break;
            }
        }

        if (*motion != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (use_player_target != 0) {
                target = primary_actor_record;
                actor->target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else if (item_action_definitions[*motion].kind == SPELL_AIM_TARGET) {
                target = actor->target;
                if (target != 0) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->target_tile_x = target_sprite->tile_x;
                    actor->target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->target =
                    scan_actor_along_heading(actor,sprite->tile_x,sprite->tile_y,actor->facing, 0x10);
                actor->target_tile_x = abs(actor->target_tile_x);
                actor->target_tile_y = abs(actor->target_tile_y);
            }
            position[0] = transform->x.w.i;
            position[1] = transform->y.w.i;
            position[2] = transform->z.w.i;
            transform = create_actor_spell_effect(actor, motion,use_player_target, &body->action_state_flags);
            if (transform == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x703);
            create_two_row_object_group(position,(*motion - 1) % 3);
            body->action_phase++;
            return;
        }

        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform,sprite->tile_x,sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = dispatch_dragon_actions;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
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
        if ((sprite->frame_index == 4 && (sprite->flags & SPRITE_ANIM_STEPPED))
            ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x3;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform,sprite->tile_x,sprite->tile_y);
        direction_table = dragon_direction_frames;

        if (sprite->frameTable != direction_table) {
            sprite->frameTable = direction_table;
            select_sprite_entry(sprite,
                direction_table[VIEW_DIRECTION(actor->facing)],
                0);
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_dragon_actions;
        advance_status_timers(actor);
        if (actor->pending_turn_updates > 0) {
            actor->pending_turn_updates--;
        }
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        break;
    }
}

/* Applies a value change and knockback, decelerates the actor, then recenters it and restores movement. */
void damp_dragon_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s16 timer;
    s32 direction;
    s32 speed_limit;
    s32 tracked_object;
    s32 x_velocity;
    s32 y_velocity;
    s32 velocity_3;
    s32 x_speed;
    s32 velocity_2;
    s32 y_speed;

    direction = FACING_DIRECTION(actor->movement_facing);

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(actor);
        motion->velocity_x.v =
            dir_step_x[direction] << 19;
        motion->velocity_y.v =
            dir_step_y[direction] << 19;
        body->action_phase++;

        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, dragon_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        timer = 5;
        if (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        }
        body->action_timer = timer;

        x_velocity = motion->velocity_x.v;
        motion->velocity_x.v = x_velocity - x_velocity / 4;
        y_velocity = motion->velocity_y.v;
        motion->velocity_y.v = y_velocity - y_velocity / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        speed_limit = 0x7FFF;
        velocity_3 = motion->velocity_x.v;
        x_speed = velocity_3;

        x_speed = abs(x_speed);
        if (speed_limit < x_speed) {
            motion->velocity_x.v = velocity_3 -
                (dir_step_x[direction] << 15);
        }
        velocity_2 = motion->velocity_y.v;
        y_speed = velocity_2;

        y_speed = abs(y_speed);
        if (speed_limit < y_speed) {
            motion->velocity_y.v = velocity_2 -
                (dir_step_y[direction] << 15);
        }

        if (body->action_timer > 0) {
            body->action_timer--;
        } else {
            if (sprite->flags & SPRITE_ANIM_DONE) {
                body->action_timer = 0;
            }

            if (actor->hp != 0) {
                s32 tile_pos;
                s32 current_x;
                s32 tile_pos_3;
                s32 current_pos_3;

                tile_pos = sprite->tile_x << 6;
                current_x = motion->x.w.i - TILE_SIZE / 2;

                motion->velocity_x.v = (tile_pos - current_x) << 15;
                tile_pos_3 = sprite->tile_y << 6;
                current_pos_3 = motion->y.w.i - TILE_SIZE / 2;

                motion->velocity_y.v = (tile_pos_3 - current_pos_3) << 15;
            } else {
                motion->velocity_x.v = 0;
                motion->velocity_y.v = 0;
            }
        }

        if (body->action_timer != 0) {
            return;
        }
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, dragon_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            s32 tile_pos;
            s32 current_x;
            s32 tile_pos_2;
            s32 current_y;

            tile_pos = sprite->tile_x << 6;
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = (tile_pos - current_x) << 16;
            tile_pos_2 = sprite->tile_y << 6;
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = (tile_pos_2 - current_y) << 16;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x,
                      sprite->tile_y);

        tracked_object = (s32)g_dungeon_status.pending_display_owner;
        if (tracked_object == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = tracked_object & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = dispatch_dragon_actions;
        return;

    default:
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_dragon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_defeat_removal(body, position, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void shrink_hopping_dragon(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_hop_and_shrink(body, motion, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void advance_dragon_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    advance_actor_removal(body, motion, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs dispatch_dragon_actions when it returns
 * nonzero.
 */
void finish_dragon_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_dragon_actions;
    }
}

/* Waits for a status effect to clear, updates actor status and activity counts, then restores movement. */
void wait_dragon_status_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *direction_anims;
            DungeonGlobalStatus *system_base;

            direction_anims = dragon_alt_direction_frames;
            sprite->frameTable = direction_anims;
            select_sprite_entry(sprite,
                direction_anims[VIEW_DIRECTION(actor->facing)],
                0);
            system_base = &g_dungeon_status;
            system_base->activity_counts.parts.pending_action_count--;
            body->action_phase++;
        }
        return;

    case ACTOR_REST_WAIT:
        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            s32 actor_flags;
            DungeonGlobalStatus *system_base;

            system_base = &g_dungeon_status;
            if (system_base->flags & TURN_ACTORS_MOVE) {
                return;
            }

            if ((actor->hp_delta != 0) &&
                (begin_ready_actor_directional_action(body, position, sprite, 0) != 0)) {
                return;
            }

            if (actor->mp == 0) {
                if (system_base->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                advance_actor_pending_action(body, position, sprite, actor);
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            actor_flags = actor->flags1C;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (actor_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, sprite, actor);
                update_dragon_parent_motion(body, position, sprite, actor);
                return;
            }

            if (actor->pending_turn_updates == 0) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (check_entity_relation(actor,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);

            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin;
                s8 coordinate;

                origin = &reference_tile_object;
                coordinate = sprite->room_index;
                if ((((coordinate == origin->room_index) &&
                    (coordinate >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < 2)) &&
                    ((generate_random_value() & 7) == 0)) {
                    clear_slots_of_type(actor, STATUS_SLEEP);
                }
            }

            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                return;
            }
            sprite->frameTable = dragon_wake_direction_frames;
            select_sprite_entry(sprite,
                dragon_wake_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);

            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->flags1C &= ~ACTOR_ASLEEP;
                body->action_callback.handler = dispatch_dragon_actions;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        sprite->frameTable = dragon_wake_direction_frames;
        select_sprite_entry(sprite,
            dragon_wake_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);

        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->flags1C &= ~ACTOR_ASLEEP;
            body->action_callback.handler = dispatch_dragon_actions;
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
        actor->flags1C &= ~ACTOR_ASLEEP;
        body->action_callback.handler = dispatch_dragon_actions;
        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_for_dragon_mp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = dragon_alt_direction_frames;
        sprite->frameTable = direction_anims;
        select_sprite_entry(sprite,
            direction_anims[VIEW_DIRECTION(entity->facing)],
            0);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
    {
        u32 entity_flags;

        if (entity->mp != 0) {

            sprite->frameTable = dragon_reset_frames;
            select_sprite_entry(sprite,
                dragon_reset_frames[VIEW_DIRECTION(entity->facing)],
                0);
            entity->flags1C |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        entity_flags = entity->flags1C;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, entity);
            return;
        }

        if (entity_flags & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, entity);
            update_dragon_parent_motion(body, position, sprite, entity);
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

        sprite->frameTable = dragon_reset_frames;
        select_sprite_entry(sprite,
            dragon_reset_frames[VIEW_DIRECTION(entity->facing)],
            0);
        entity->flags1C |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
    }
        break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->flags1C &= ~(ACTOR_ASLEEP | ACTOR_MP_EMPTY);
            body->action_callback.handler = dispatch_dragon_actions;
        }

        return;
    }
}

/*
 * Resumes the main actor handler after parent motion completes and the signed floor-trap check is
 * positive; during motion, restores movement frames when the alternate table is active and flags
 * 0x208 are clear.
 */
void update_dragon_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
 if(update_actor_transform_from_parent(body,motion,sprite,actor)!=0) {
  if(check_actor_floor_trap(sprite,actor)>0) body->action_callback.handler=dispatch_dragon_actions;
 } else if(sprite->frameTable==dragon_alt_direction_frames && !(actor->flags1C&(ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
  sprite->frameTable=dragon_frame_set_5;
  select_sprite_entry(sprite,dragon_frame_set_5[VIEW_DIRECTION(actor->facing)],0);
 }
}

/*
 * Runs update_thrown_actor_travel and installs dispatch_dragon_actions only when it
 * succeeds and the signed floor-trap check returns positive.
 */
void finish_dragon_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.address = &dispatch_dragon_actions;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_dragon_actions when it
 * returns nonzero.
 */
void finish_dragon_terrain_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_dragon_actions;
    }
}

/*
 * Runs update_actor_random_warp and installs dispatch_dragon_actions when it returns
 * nonzero.
 */
void update_dragon_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_dragon_actions;
    }
}

/* Runs update_actor_fade_in and installs dispatch_dragon_actions when it returns nonzero. */
void finish_dragon_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, sprite)) {
        body->action_callback.handler = dispatch_dragon_actions;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_dragon_actions when it
 * returns positive.
 */
void finish_dragon_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_dragon_actions;
    }
}

/*
 * Runs propagate_actor_action_flag and installs dispatch_dragon_actions when it returns
 * positive.
 */
void finish_dragon_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (propagate_actor_action_flag(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_dragon_actions;
    }
}
