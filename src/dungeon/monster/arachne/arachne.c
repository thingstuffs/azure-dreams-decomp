#include "engine/graphics/line_packet.h"
#include "shared/ot_link.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "shared/object_node.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Arachne actor spawning, action updates, movement, and wireframe effects. */
#include "dungeon/monster/arachne.h"
#include "shared/actor_action_flags.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "engine/cd.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "slus.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "dungeon/actor/animation.h"
#include "dungeon/level/terrain_surface_height_api.h"

ActorRecord *(*const resource12_slot0_entry0)(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_arachne_slot_g;
void (*const resource12_slot0_entry1)(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part) = update_arachne_motion_and_facing;

/* Creates an Arachne actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_arachne_slot_g(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ActorRecord *work;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    void *resource;
    ActorRecord *actor;
    s32 left;
    s32 right;
    s8 saved_tile_x;
    s8 saved_tile_y;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_arachne_motion_and_facing;
        work->species = MONSTER_ARACHNE;
        register_node(obj, project_sprite_chain);

        resource = arachne_direction_frames;
        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = spawn_flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->frameTable = resource;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            left = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            right = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = left;
            work->flags1C = right;
        } else if (kind >= 2) {
            left = work->flags14 | ACTOR_CLASS_ENABLED;
            right = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = left;
            work->flags1C = right;
        } else {
            if ((spawn_flags & ~3) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    left = generate_random_value();
                    if (left & 1) {
                        set_or_clear_actor_status_slot(work, 1,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = arachne_alt_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_arachne_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part)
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
        if (callback == dispatch_monster_actions_without_special_wait_on_level_up) {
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
    arachne_callbacks[entity->action_id](entity, motion, part, entity);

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
                ground_height = sample_terrain_surface_height(tile_center(part->tile_x),
                    tile_center(part->tile_y),
                    entity_base->ground_height - HEIGHT_STEP);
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

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. Stands in
 * the banks of Arachne, Block and Unicorn. */
void dispatch_monster_actions_without_special_wait_on_level_up(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *effect_table;
    s16 path_distance;
    s16 target_angle;
    s32 actor_flags;
    s8 tile_id;
    u16 action_flags;
    ActorRecord *owner;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        entity->action_id = ACTOR_STATE_NO_OP;
        advance_actor_path_script_step(entity, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        u8 *effects;

        advance_actor_pending_action(entity, position, sprite, actor);
        if (sprite->frameTable == arachne_alt_direction_frames) {
            return;
        }
        effects = arachne_reset_frames;
        SELECT_VIEW_FRAMES(sprite, effects, actor->facing);
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == arachne_alt_direction_frames) {
            entity->action_id = ACTOR_STATE_ASLEEP;
            entity->action_phase = ACTOR_REST_WAIT;
            entity->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(entity, position, sprite, arachne_reset_frames) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(entity, position, sprite, actor);
            return;
        }

        if (entity->action_id != ACTOR_STATE_NO_OP) {
            u8 *effect = arachne_direction_frames;

            if (sprite->frameTable != effect) {
                SELECT_VIEW_FRAMES(sprite, effect, actor->facing);
            }
            entity->action_id = ACTOR_STATE_NO_OP;
        }

        entity->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(entity, position, sprite, arachne_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(entity, position, sprite, actor);
            update_arachne_parent_motion(entity, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            if (process_selected_actor_record(entity, position, sprite, actor) != 0) {
                wait_for_arachne_activity(entity, position, sprite, actor);
            }
        }
    }

    tile_id = ((s8)find_active_rect_containing_point((u8)sprite->tile_x, (u8)sprite->tile_y));
    sprite->room_index = tile_id;

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_arachne_move(entity, position, sprite, actor);
            return;
        }

        action_flags = actor->action_flags;
        if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(
                        actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_arachne_path(entity, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                choose_arachne_move(entity, position, sprite, actor);
                return;
            }
        }

        switch ((actor->action_flags & ACTOR_ACTION_CODE_MASK) - 1) {
        case TURN_ACTION_ATTACK - 1:
        case TURN_ACTION_SPECIAL - 1:
            if (try_arachne_attack(entity, position, sprite, actor) != 0) {
                return;
            }
            begin_arachne_attack(entity, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1 - 1:
        case TURN_ACTION_COMBINED_2 - 1:
        case TURN_ACTION_COMBINED_3 - 1:
            target_angle = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &path_distance);
            owner = primary_actor_record;
            actor->facing = target_angle;
            if (owner->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(entity, position, sprite, arachne_frame_set, dispatch_monster_actions_without_special_wait_on_level_up);
                return;
            }

        /* fallthrough */
        case TURN_ACTION_WAIT - 1:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1 - 1:
        case TURN_ACTION_ABILITY_2 - 1:
        case TURN_ACTION_ABILITY_3 - 1:
            begin_actor_spell_action(entity, position, sprite, arachne_frame_set, dispatch_monster_actions_without_special_wait_on_level_up);
            return;

        default:
            choose_arachne_move(entity, position, sprite, actor);
            return;
        }
    }

    actor_flags = actor->flags1C;
    if ((actor_flags & ACTOR_PLAYER_SIDE) == 0) {
        if ((tile_id < 0) ||
            ((dungeon_rooms[tile_id].flags & ROOM_HOLY_BEAM) == 0)) {
            if ((actor_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) == 0) {
                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &path_distance);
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
    effect_table = arachne_direction_frames;
    if (sprite->frameTable == effect_table) {
        return;
    }
    SELECT_VIEW_FRAMES(sprite, effect_table, actor->facing);
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_actor_path_script_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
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

    if (sprite->frameTable != arachne_move_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, arachne_move_direction_frames, actor->facing);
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
            begin_arachne_directional_animation(body, position, sprite, actor);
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
void choose_arachne_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
            try_arachne_attack(body, position, sprite, actor_data) == 0) {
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
                    dir_step_x[(actor_data->approach_direction + (primary_actor_record->facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];
                target_y = reference_tile_object.tile_y +
                    dir_step_y[(actor_data->approach_direction + (primary_actor_record->facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];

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
                    (actor_data->facing >> DIRECTION_SHIFT) & 0xFFFF, sprite->tile_x, sprite->tile_y,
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
                            (actor_data->facing >> DIRECTION_SHIFT) & 0xFFFF, sprite->tile_x, sprite->tile_y,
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
 * from arachne_hop_start_direction_frames.
 */
void begin_arachne_directional_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *display, ActorRecord *actor) {
    u8 *directionTable;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    directionTable = arachne_hop_start_direction_frames;
    SELECT_VIEW_FRAMES(display, directionTable, actor->facing);
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->facing);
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
        actor->accuracy = ACCURACY_NORMAL;
        actor->attack_bonus = 0;
        SELECT_VIEW_FRAMES(sprite, arachne_direction_frames, actor->facing);
        actor->pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        return 1;
    }
    return -1;
}


/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, arachne_direction_frames, actor->facing);
            actor->pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
            actor->accuracy = ACCURACY_NORMAL;
            actor->attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 relink_arachne_path(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;

    state_type = relink_entity_and_clear_high_flag(position, sprite, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_state_arg != 0) {
        choose_arachne_move(entity, position, sprite, entity);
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
        choose_arachne_move(entity, position, sprite, entity);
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
 * On completed movement, spends MP and advances status timers, resuming target selection only
 * after a positive signed floor-trap result. Clears the secondary action halfword when dungeon
 * status flag 0x80 is set. /
 */
void finish_arachne_tile_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        body->height_offset.value = 0;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = 0;
    }
}

/* Arcs to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void complete_arachne_arc_movement(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 target_distance;
    s32 frames_left;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, arachne_hop_direction_frames, actor->facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        motion->velocity_z.v = -0x100000;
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

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            target_y = tile_origin(sprite->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = ((target_y - current_y) << 16) /
                body->action_timer;
            body->action_work.height += motion->velocity_z.v;
            motion->velocity_z.v += 0x40000;
        }
        body->height_offset.value += body->action_work.height;
        if (body->action_timer < 0) {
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
            SELECT_VIEW_FRAMES(sprite, arachne_landing_direction_frames, actor->facing);
            body->action_phase++;
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        u32 count;
        s32 signed_count;

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);

        signed_count = g_dungeon_status.activity_counts.parts.pending_movement_count;
        count = (u16)g_dungeon_status.activity_counts.parts.pending_movement_count;

        if (signed_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count = count - 1;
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
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &target_distance);
            }
        }

        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
            on_actor_status_updated(actor);
        }
    }
}

/*
 * Runs update_linked_actor_motion and installs dispatch_monster_actions_without_special_wait_on_level_up only when it
 * succeeds and the signed floor-trap check returns positive.
 */
void finish_arachne_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        }
    }
}

/* ActorRecord.action_phase of the attack. */
enum ArachneAttackPhase {
    ARACHNE_ATTACK_BEGIN = 0, /* step back; off screen do the damage at once and go to RETURN */
    ARACHNE_ATTACK_STEP_BACK = 1, /* wait eight ticks, then set the attack frames */
    ARACHNE_ATTACK_SHOOT = 2, /* at frame 4 create the web and hold the frame; off screen at once */
    ARACHNE_ATTACK_HIT = 3, /* do the damage when ten ticks are left, wait for the rest */
    ARACHNE_ATTACK_RECOVER = 4, /* wait eight ticks, then set the walk frames */
    ARACHNE_ATTACK_RETURN = 0xFF, /* glide back for four ticks or until the frames end, spend MP, give control back */
};

/* Animates a backward step and wireframe attack, applies damage, then recenters the actor and spends MP. */
void advance_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR effect_offset;
    s32 dir_x;
    s32 dir_y;
    s32 dir_offset;
    s32 state;
    s16 timer;
    s32 shifted_timer;
    ActorRecord *action_actor;
    ObjectNodeHeader *effect;
    ArachneActionEffectBody *effect_data;

    state = body->action_phase;
    dir_offset = (actor->facing >> 8) & 0xE;
    dir_x = dir_step_x[dir_offset >> 1];
    dir_y = dir_step_y[dir_offset >> 1];
    timer = (u16)body->action_timer - 1;
    body->action_timer = timer;

    switch (state) {
    case ARACHNE_ATTACK_BEGIN:
        action_actor = actor;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ARACHNE_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(action_actor, sprite, action_actor->facing, 1);
            return;
        }
        position->velocity_x.v = (-dir_x) << 17;
        position->velocity_y.v = (-dir_y) << 17;
        position->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, arachne_move_direction_frames, actor->facing);
        timer = 8;
        body->action_timer = timer; body->action_phase++;
        return;
    case ARACHNE_ATTACK_STEP_BACK:
        shifted_timer = timer << 16;
        if (shifted_timer > 0)
            return;
        position->velocity_x.v = position->velocity_y.v = 0;
        SELECT_VIEW_FRAMES(sprite, arachne_frame_set, actor->facing);
        body->action_phase++;
        return;
    case ARACHNE_ATTACK_SHOOT:
        if (((sprite->frame_index == 4) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x10;
            if (resolve_record_orientation_or_fallback(sprite->source, sprite, &effect_offset, 0) == 0) {
                effect_offset.vz = 0;
                effect_offset.vy = 0;
                effect_offset.vx = 0;
            }
            effect = allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
            if (effect != NULL) {
                register_node(effect, build_linked_curved_wireframe_grid);
                effect->update_callback = dim_effect_after_delay;
                effect_data = NODE_BODY(effect);
                effect_data->origin.vx = position->x.w.i + effect_offset.vx;
                effect_data->origin.vy = position->y.w.i + effect_offset.vy;
                effect_data->origin.vz = position->z.w.i + effect_offset.vz;
                effect_data->color = 0xC0C0C0;
                effect_data->expand_ticks_left = 8;
                effect_data->ground_delta =
                    sample_terrain_surface_height(tile_origin(sprite->tile_x + dir_x),
                        tile_origin(sprite->tile_y + dir_y), position->z.w.i - 0x80) -
                    position->z.w.i;
                effect_data->facing = actor->facing;
            }
            body->action_phase++;
            return;
        }
        return;
    case ARACHNE_ATTACK_HIT:
        if (timer == 0xA) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            play_sound_if_enabled(0x813);
        }
        if (body->action_timer > 0)
            return;
        body->action_timer = 8;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;
    case ARACHNE_ATTACK_RECOVER:
        if (timer > 0)
            return;
        SELECT_VIEW_FRAMES(sprite, arachne_move_direction_frames, actor->facing);
        body->action_timer = state;
        body->action_phase = ARACHNE_ATTACK_RETURN;
        return;
    case ARACHNE_ATTACK_RETURN:
        position->velocity_x.v =
            ((tile_center(sprite->tile_x) << 16) -
                  position->x.v) >> 1;
        position->velocity_y.v =
            ((tile_center(sprite->tile_y) << 16) -
                  position->y.v) >> 1;
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) ||
            (body->action_timer <= 0)) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            if (actor->pending_turn_updates == 0) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        return;
    default:
        return;
    }
}

/* Starts a targeted spell with a two-row effect, then restores movement and status after the animation. */
void advance_actor_motion_and_wait(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor)
{
    SVECTOR saved_pos;
    u8 *motion;
    s16 special_motion;
    ActorRecord *target;
    DungeonGlobalStatus *action_state;
    u8 *idle_frames;

    special_motion = 0;
    switch (body->action_phase) {
    case ACTOR_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                special_motion = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                motion = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2:
                special_motion = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                motion = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1:
                special_motion = 1;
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
            SpriteFrameState *target_sprite;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (special_motion != 0) {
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
                    scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y, actor->facing, SPELL_CAST_SCAN_TILES);
                actor->target_tile_x = abs(actor->target_tile_x);
                actor->target_tile_y = abs(actor->target_tile_y);
            }
            saved_pos.vx = transform->x.w.i;
            saved_pos.vy = transform->y.w.i;
            saved_pos.vz = transform->z.w.i;
            transform = create_actor_spell_effect(actor, motion, special_motion, &body->action_state_flags);
            if (transform == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            create_two_row_object_group(&saved_pos, (*motion - 1) % 3);
            body->action_phase++;
            return;
        }

        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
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
        if ((sprite->frame_index == 4 && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x20;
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
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
        idle_frames = arachne_direction_frames;

        if (sprite->frameTable != idle_frames) {
            SELECT_VIEW_FRAMES(sprite, idle_frames, actor->facing);
        }
        action_state = &g_dungeon_status;
        if (action_state->active_actor != 0) {
            return;
        }
        action_state->activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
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
void update_arachne_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s16 timer;
    s32 direction;
    s32 tracked_addr;

    direction = FACING_DIRECTION(actor->movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(actor);
        motion->velocity_x.v =
            dir_step_x[direction] << 18;
        motion->velocity_y.v =
            dir_step_y[direction] << 18;
        body->action_phase++;

        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, arachne_reset_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        body->action_timer = timer;
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -=
            dir_step_x[direction] << 14;
        motion->velocity_y.v -=
            dir_step_y[direction] << 14;
        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
            return;
        }
        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, arachne_reset_frames);
            return;
        } else {
            body->action_timer = 8;
            body->action_phase++;
        }
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - current_x) << 15) >> 1;
            target_y = tile_origin(sprite->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = ((target_y - current_y) << 15) >> 1;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_addr = (s32)g_dungeon_status.pending_display_owner;
        if (tracked_addr == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = tracked_addr & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        return;

    default:
        return;
    }
}

/* Fades and flashes the defeated actor, awards experience, clears tile occupancy, and unlinks it. */
void advance_entity_fade_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 object_status;
    s32 status_mask;
    s32 direction_index;
    s32 fade_delta;
    s32 strength;
    s16 timer;
    u8 x;
    u8 y;
    u8 *facing_frames_2;

    switch (body->action_phase) {
    case ACTOR_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase = ACTOR_DEFEAT_ANNOUNCE;
                        /* fallthrough */
    case ACTOR_DEFEAT_ANNOUNCE:
        object_status = actor->flags14;
        if (object_status & ACTOR_PARTY_MEMBER) {
            status_mask = object_status & ACTOR_STAND_IN;
            if (status_mask == 0) {
                announce_familiar_defeat(actor);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->clut -= CLUT_ROWS(2);
        actor->flags1C |= ACTOR_NO_STATUS_TINT;
        sprite->color.word = COLOR_NEUTRAL;
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_PLAY_OUT:
        sprite->color.word += 0xFFF7F7F8;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        actor->flags1C |= ACTOR_NO_STATUS_TINT;
        sprite->frameTable = arachne_wake_and_fade_direction_frames;
        body->action_data.halves.low = 0x80;
        body->action_timer = 0;
        direction_index = VIEW_DIRECTION(actor->facing);
        facing_frames_2 = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames_2[direction_index], 0);
        body->action_phase++;
        return;
    case ACTOR_DEFEAT_FADE_OUT:
        fade_delta = -0x80808;
        actor->flags1C |= ACTOR_NO_STATUS_TINT;
        sprite->color.word += fade_delta;
        if ((sprite->tpage_abr == BLEND_ADD) && ((u8)sprite->color.word < 0x40)) {
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->color.word = 0xF0F0F0;
        }
        body->action_timer--;
        if (body->action_timer >= 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        } else {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            timer = body->action_data.halves.low + 0x60;
            body->action_data.halves.low = timer;
            body->action_timer = timer >> 8;
        }
        if ((sprite->frame_index == 2) && (sprite->flags & SPRITE_ANIM_STEPPED)) {
            u8 *facing_frames;

            direction_index = VIEW_DIRECTION(actor->facing);
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite, facing_frames[direction_index], 0);
        }
        if ((u8)sprite->color.word < 0x11) {
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
            }
            distribute_experience_and_report_gains(actor);
            detach_record_and_update_slot_state(actor);
            x = sprite->tile_x;
            y = sprite->tile_y;
            strength = TILE_OTHER_SIDE_COUNT_MASK;
            if (actor->flags1C & ACTOR_PLAYER_SIDE) {
                strength = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(x, y, strength);
            unlink_entity_node(actor);
            NODE_MARK_REMOVE(actor);
        }
        return;
    default:
        return;
    }
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void advance_arachne_hop_and_shrink(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_hop_and_shrink(body, motion, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void advance_arachne_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    advance_actor_removal(body, motion, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs dispatch_monster_actions_without_special_wait_on_level_up when it returns
 * nonzero.
 */
void finish_arachne_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/* Waits for a status effect to clear, updates actor status and activity counts, then restores movement. */
void advance_arachne_status_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *direction_anims;
            DungeonGlobalStatus *system_base;

            direction_anims = arachne_alt_direction_frames;
            SELECT_VIEW_FRAMES(sprite, direction_anims, actor->facing);
            system_base = &g_dungeon_status;
            system_base->activity_counts.parts.pending_action_count--;
            body->action_phase++;
        }
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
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
                update_arachne_parent_motion(body, position, sprite, actor);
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

            if (get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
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

            if (get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, arachne_wake_and_fade_direction_frames, actor->facing);

            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->flags1C &= ~ACTOR_ASLEEP;
                body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        SELECT_VIEW_FRAMES(sprite, arachne_wake_and_fade_direction_frames, actor->facing);

        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->flags1C &= ~ACTOR_ASLEEP;
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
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
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void resume_arachne_after_status_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = arachne_alt_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, entity->facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
    {
        u32 entity_flags;

        if (entity->mp != 0) {

            SELECT_VIEW_FRAMES(sprite, arachne_reset_frames, entity->facing);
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
            update_arachne_parent_motion(body, position, sprite, entity);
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

        SELECT_VIEW_FRAMES(sprite, arachne_reset_frames, entity->facing);
        entity->flags1C |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
    }
        break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->flags1C &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        }

        return;
    }
}

/*
 * Resumes target selection after parent motion completes and the signed floor-trap check is
 * positive; during motion, restores movement frames when the alternate table is active and flags
 * 0x208 are clear.
 */
void update_arachne_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_transform_from_parent(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
            return;
        }
    } else if (sprite->frameTable == arachne_alt_direction_frames &&
               !(actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, arachne_move_direction_frames, actor->facing);
    }
}

/*
 * Runs update_thrown_actor_travel and installs dispatch_monster_actions_without_special_wait_on_level_up only when it
 * succeeds and the signed floor-trap check returns positive.
 */
void finish_arachne_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_thrown_actor_travel(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        }
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_monster_actions_without_special_wait_on_level_up when it
 * returns nonzero.
 */
void finish_arachne_terrain_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/*
 * Runs update_actor_random_warp and installs dispatch_monster_actions_without_special_wait_on_level_up when it
 * returns nonzero.
 */
void update_arachne_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/*
 * Runs update_actor_fade_in and installs dispatch_monster_actions_without_special_wait_on_level_up when it returns
 * nonzero.
 */
void finish_arachne_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, sprite)) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/* Waits for the effect delay, then dims its color until it can be removed. */
void dim_effect_after_delay(ArachneActionEffectBody *effect) {
    switch (effect->dim_phase) {
    case 0:
        effect->expand_ticks_left--;
        if (effect->expand_ticks_left > 0) {
            return;
        }
        effect->dim_phase++;
        return;

    case 1:
        if ((u8)effect->color < 0x11) {
            ObjectFlagBlock *flags = &object_flag_block;

            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            flags->flags |= OBJECT_REMOVE_PENDING;
            return;
        } else {
            effect->color += 0xFFEFEFF0;
            return;
        }
    }
}

/* Projects curved grids for linked effects and queues their visible line segments by depth. */
s32 build_linked_curved_wireframe_grid(ArachneActionEffectBody *body, ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    ArachneGridFrame frame;
    s32 height;
    ArachneActionEffectBody *effect;
    s16 *vertex_depths;
    u16 *transform_work;
    s16 *depth_base;
    s32 *xy_base;
    s32 *xy_row;
    s16 *ring_depth_row;
    s32 *vertical_xy_row;
    s32 *screen_xy;
    SVECTOR *point_base;
    s16 *vertical_depth_row;
    s32 *ring_xy;
    ProjectedLineG2 *line;
    DR_MODE *tpage;
    GpuContext *display;
    s32 row;
    s32 col;
    s32 ot_index;
    s32 sin_angle;
    s32 cos_angle;
    s32 addr_mask;
    GameWork *display_root = &g_game_work;

    /* Keep the depth index first when adding the ordering table base. */

    screen_xy = POINT_LIST_SCRATCH->screen_xy;
    vertex_depths = POINT_LIST_SCRATCH->depths;
    transform_work = POINT_LIST_SCRATCH->gte_discard;
    addr_mask = 0x00FFFFFF;

    for (;;) {
        SVECTOR *point;
        s32 angle;
        s32 point_offset;
        s16 *vertex_depth;
        s32 *xy;
        s16 *ring_depth;
        ObjectNodeHeader *next;

        frame.transform.source = &frame.points[0][0];
        frame.transform.destination = &frame.points[0][0];
        frame.transform.rotation.vy = 0;
        frame.transform.rotation.vz = body->facing - ANGLE_QUARTER_TURN;
        effect = body;
        /* BYTES: the original makes this test but the branch left no code; the statement inside is a stand-in that nothing reads. */
        if (screen_xy[0] && position) {
            /* The original compilation reads
             * the scratch word
             * and the successor
             * field, then drops the
             * conditional update because nothing
             * reads its result.
             * The loop tail
             * still follows the successor. */
            row = 0;
        }
        frame.transform.rotation.vx = ((s16)ratan2(body->ground_delta, 0x40));
        row = 0;
grid_row:
        col = 7;
grid_loop:
        height = row * ((8 - effect->expand_ticks_left) << 4);
        point_base = &frame.points[0][0];
        point_offset = col << 3;
        point_offset += row << 6;
        /* BYTES: Indexing the grid by row and column changes the point address. */
        point = (SVECTOR *)((u8 *)point_base + point_offset);

        if (height < 0) {
            height += 7;
        }
        point->vy = height >> 3;
        angle = col << 9;
        sin_angle = rsin(angle);
        point->vx = (sin_angle * rsin(
            ((point->vy << 16) >> 12) + 0x800)) >> 18;
        cos_angle = rcos(angle);
        point->vz = (cos_angle * rsin(
            ((point->vy << 16) >> 12) + 0x800)) >> 18;
        col--;
        if (col >= 0) {
            goto grid_loop;
        }
        row++;
        if (row < 8) {
            goto grid_row;
        }

        frame.transform.count = 0x40;
        frame.transform.translation = effect->origin;
        frame.transform.rotation_mode = 1;
        transform_rotated_vertices(&frame.transform);

        func_80065770(frame.points, screen_xy, vertex_depths, transform_work, transform_work, frame.transform.count);
        row = 0x38;
        vertical_xy_row = screen_xy + 56;
        vertical_depth_row = vertex_depths + 56;
        while (row > 0) {
            col = 7;
            xy = vertical_xy_row + 7;
            vertex_depth = vertical_depth_row + 7;
            while (col >= 0) {
                ot_index = (vertex_depth[0] +
                    vertex_depth[-8]) >> 3;
                if ((u32)ot_index < 0x1E0) {
                    display = display_root->draw_buffer;
                    line = display->packetCursor;
                    display->packetCursor = line + 1;

                    display = display_root->draw_buffer;
                    tpage = display->packetCursor;
                    display->packetCursor = tpage + 1;

                    SetDrawMode(tpage, 0, 0, GetTPage(0, 1, 0, 0), 0);

                    line->color0 = effect->color;
                    line->color1 = effect->color;
                    SetLineG2(line);
                    SetSemiTrans(line, 1);

                    line->xy0 = xy[0];
                    line->xy1 = xy[-8];

                    line->tag = (line->tag & 0xFF000000) |
                        ((*(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE))) & addr_mask);
                    OT_SETADDR(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE), line, -0x1000000, addr_mask);

                    tpage->tag = (tpage->tag & 0xFF000000) |
                        ((*(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE))) & addr_mask);
                    OT_SETADDR(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE), tpage, 0xFF000000, addr_mask);
                }
                xy--;
                vertex_depth--;
                col--;
            }
            vertical_depth_row -= 8;
            vertical_xy_row -= 8;
            row -= 8;
        }

        row = 0x30;
        xy_row = screen_xy + 48;
        ring_depth_row = vertex_depths + 48;
        while (row > 0) {
            depth_base = ring_depth_row;
            ring_xy = xy_row + 7;
            xy_base = xy_row;
            col = 7;
            ring_depth = ring_depth_row + 7;
            while (col >= 0) {
                s32 next_col = (col + 1) & 7;
                ot_index = (ring_depth[0] +
                    depth_base[next_col]) >> 3;
                if ((u32)ot_index < 0x1E0) {
                    display = display_root->draw_buffer;
                    line = display->packetCursor;
                    display->packetCursor = line + 1;

                    display = display_root->draw_buffer;
                    tpage = display->packetCursor;
                    display->packetCursor = tpage + 1;

                    SetDrawMode(tpage, 0, 0, GetTPage(0, 1, 0, 0), 0);

                    line->color0 = effect->color;
                    line->color1 = effect->color;
                    SetLineG2(line);
                    SetSemiTrans(line, 1);

                    line->xy0 = ring_xy[0];
                    line->xy1 = xy_base[next_col];

                    line->tag = (line->tag & 0xFF000000) |
                        ((*(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE))) & addr_mask);
                    OT_SETADDR(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE), line, -0x1000000, addr_mask);

                    tpage->tag = (tpage->tag & 0xFF000000) |
                        ((*(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE))) & addr_mask);
                    OT_SETADDR(ot_index + (display_root->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE), tpage, 0xFF000000, addr_mask);
                }
                ring_xy--;
                ring_depth--;
                col--;
            }
            xy_row -= 8;
            ring_depth_row -= 8;
            row -= 8;
        }

        next = NODE_HEADER(body)->chain_next;
        if (next == NULL) {
            break;
        }
        body = NODE_BODY(next);
        position = next->position;
    }
    return 0;
}

/* Projects visible sprites in the linked effect chain using the shared depth adjustment. */
s32 project_arachne_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite, s32 unused)
{
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = arachne_sprite_vertex_y_offset;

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

/* Transforms line endpoints and queues colored line and drawing-mode packets at the adjusted depth. */
void transform_and_queue_line_packets(ArachneLineSegmentBody *endpoints, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    GpuContext *draw_context;
    FlatLinePacket *line_packet;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *draw_packet;
    GameWork *work_base;
    GpuContext *context;
    SVECTOR *start_vertex;
    s32 *depth_cue;
    s32 *transform_flags;
    u16 flags;
    u16 field_value;
    s32 color_word;
    u16 end_z;
    s32 depth_index;
    MATRIX matrix;

    work_base = &g_game_work;
    scratch->ordering_table = &work_base->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = 0x2000;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    depth_cue = &scratch->depth_cue;
    transform_flags = &scratch->gte_flag;
    start_vertex = &scratch->vertices[0];

    field_value = sprite->flags;
    context = work_base->draw_buffer;
    scratch->render_flags = field_value;
    line_packet = context->packetCursor;
    context->packetCursor = line_packet + 1;

    field_value = endpoints->first.x;
    scratch->vertices[0].vx = scratch->vertices[2].vx = field_value;
    field_value = endpoints->second.x;
    scratch->vertices[1].vx = scratch->vertices[3].vx = field_value;
    field_value = endpoints->first.y;
    scratch->vertices[0].vy = scratch->vertices[2].vy = field_value;
    field_value = endpoints->second.y;
    scratch->vertices[1].vy = scratch->vertices[3].vy = field_value;
    field_value = endpoints->first.z;
    scratch->vertices[0].vz = scratch->vertices[2].vz = field_value;
    end_z = endpoints->second.z;
    work_base = &g_game_work;
    scratch->vertices[1].vz = scratch->vertices[3].vz = end_z;
    depth_index = RotAverage4(start_vertex, &scratch->vertices[1],
                          &scratch->vertices[2], &scratch->vertices[3],
                          &line_packet->first_xy, &line_packet->second_xy,
                          &line_packet->first_xy, &line_packet->second_xy,
                          depth_cue, transform_flags);
    depth_index = depth_index - depth_bias - 6;
    scratch->ot_index = depth_index;
    flags = scratch->render_flags;

    if (flags & 8) {
        u8 color_code;
        if (flags & 4) {
            color_code = sprite->color.c.code | 2;
        } else {
            color_code = sprite->color.c.code & 0xFD;
        }
        sprite->color.c.code = color_code;
    }

    color_word = sprite->color.word;
    line_packet->tag.len = 3;
    line_packet->color.word = color_word;
    line_packet->color.c.code = 0x40;
    flags = scratch->render_flags;
    if (flags & 8) {
        s32 line_code = flags & 4;
        if (line_code) {
            line_code = 0x42;
        } else {
            line_code = 0x40;
        }
        line_packet->color.c.code = line_code;
    }

    addPrim(&scratch->ordering_table[scratch->ot_index], line_packet);

    draw_context = work_base->draw_buffer;
    draw_packet = draw_context->packetCursor;
    draw_context->packetCursor = draw_packet + 1;
    SetDrawMode(draw_packet, 0, 0, GetTPage(0, 1, 0, 0), 0);

    addPrim(&scratch->ordering_table[scratch->ot_index], draw_packet);

    PopMatrix();
}

/* Traverses linked effect nodes and projects each node's line endpoints into render packets. */
s32 queue_line_packets_for_node_chain(ArachneLineSegmentBody *initial_state, ObjectPosition *position, SpriteFrameState *sprite) {
    ArachneLineSegmentBody *state = initial_state;
    ObjectNodeHeader *next_node;

    for (;;) {
        transform_and_queue_line_packets(state, position, sprite, 0);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            return 0;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/*
 * Decrements the 16-bit lifetime and sets local and global removal flags when the signed result is
 * zero or negative.
 */
void count_down_lifetime_and_flag_removal(ArachneLineSegmentBody *segment) {
    segment->ticks--;
    if (segment->ticks <= 0) {
        NODE_MARK_REMOVE(segment);
    }
}

/* Builds opening and closing spherical wireframe segments and expires the effect when its timer runs out. */
void build_animated_spherical_wireframe(WireframeSphereBody *effect, ObjectPosition *origin, SpriteFrameState *sprite) {
    s16 ring_angles[10];
    ArachneVertex vertices[10][6];
    s16 i;
    s16 j;
    s16 k;
    s16 sector_radius;
    s32 radius;
    s32 scale;
    s32 angle_sine;
    ObjectNodeHeader *object;
    ArachneLineSegmentBody *line;
    SpriteFrameState *render;
    ObjectPosition *position;

    switch (effect->phase) {
    case 0:
        scale = 0x1E;
        ring_angles[0] = -effect->angular_progress + ANGLE_QUARTER_TURN;
        for (i = 1; i < 10; i++) {
            ring_angles[i] = ring_angles[i - 1] + 0xCC;
            if (ring_angles[i] > 0x400) {
                ring_angles[i] = 0x400;
            }
        }
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 6; j++) {
                angle_sine = rsin(ring_angles[i]);
                radius = scale;
                vertices[i][j].z = (radius * angle_sine) >> 12;
                sector_radius = (radius * rcos(ring_angles[i])) >> 12;
                vertices[i][j].x = (sector_radius * rcos(j * 682)) >> 12;
                vertices[i][j].y = (sector_radius * rsin(j * 682)) >> 12;
            }
        }
        effect->angular_progress += 0x64;
        if (effect->angular_progress >= ANGLE_HALF_TURN) {
            effect->angular_progress = ANGLE_HALF_TURN;
        }
        if (effect->ticks_remaining < 0x16) {
            effect->angular_progress = 0;
            effect->phase++;
        }
        break;
    case 1:
        scale = 0x1E;
        ring_angles[9] = -effect->angular_progress + ANGLE_QUARTER_TURN;
        for (i = 8; i != 0; i--) {
            ring_angles[i] = ring_angles[i + 1] - 0xCC;
            if (ring_angles[i] < -0x400) {
                ring_angles[i] = -0x400;
            }
        }
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 6; j++) {
                angle_sine = rsin(ring_angles[i]);
                radius = scale;
                vertices[i][j].z = (radius * angle_sine) >> 12;
                sector_radius = (radius * rcos(ring_angles[i])) >> 12;
                vertices[i][j].x = (sector_radius * rcos(j * 682)) >> 12;
                vertices[i][j].y = (sector_radius * rsin(j * 682)) >> 12;
            }
        }
        effect->angular_progress += 0x64;
        if (effect->angular_progress >= ANGLE_HALF_TURN) {
            effect->angular_progress = ANGLE_HALF_TURN;
        }
        break;
    case 2:
        break;
    }
    for (k = 0; k < 6; k++) {
        for (j = 0; j < 9; j++) {
            object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (object != NULL) {
                line = NODE_BODY(object);
                line->ticks = 1;
                line->total_ticks = 1;
                object->update_callback = count_down_lifetime_and_flag_removal;
                register_node(object, &queue_line_packets_for_node_chain);
                render = object->sprite;
                render->tpage_abr = BLEND_ADD;
                render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                position = object->position;
                position->x.v = origin->x.v;
                position->y.v = origin->y.v;
                position->z.v = origin->z.v;
                render = object->sprite;
                render->scale_x = render->scale_y = ONE;
                render->color.c.r = sprite->color.c.r;
                render->color.c.g = sprite->color.c.g;
                render->color.c.b = sprite->color.c.b;
                line->first.x = vertices[j + 1][k].x;
                line->first.y = vertices[j + 1][k].y;
                line->first.z = vertices[j + 1][k].z;
                line->second.x = vertices[j][k].x;
                line->second.y = vertices[j][k].y;
                line->second.z = vertices[j][k].z;
            }
        }
    }
    for (j = 1; j < 9; j++) {
        for (k = 0; k < 6; k++) {
            object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (object != NULL) {
                line = NODE_BODY(object);
                line->ticks = 1;
                line->total_ticks = 1;
                object->update_callback = count_down_lifetime_and_flag_removal;
                register_node(object, &queue_line_packets_for_node_chain);
                render = object->sprite;
                render->tpage_abr = BLEND_ADD;
                render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                position = object->position;
                position->x.v = origin->x.v;
                position->y.v = origin->y.v;
                position->z.v = origin->z.v;
                render = object->sprite;
                render->scale_x = render->scale_y = ONE;
                render->color.c.r = sprite->color.c.r;
                render->color.c.g = sprite->color.c.g;
                render->color.c.b = sprite->color.c.b;
                if (k != 5) {
                    line->first.x = vertices[j][k + 1].x;
                    line->first.y = vertices[j][k + 1].y;
                    line->first.z = vertices[j][k + 1].z;
                } else {
                    line->first.x = vertices[j][0].x;
                    line->first.y = vertices[j][0].y;
                    line->first.z = vertices[j][0].z;
                }
                line->second.x = vertices[j][k].x;
                line->second.y = vertices[j][k].y;
                line->second.z = vertices[j][k].z;
            }
        }
    }
    if (--effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a gray spherical wireframe effect offset vertically from the supplied position. */
void create_wireframe_sphere_effect(void *source_arg, ObjectPosition *spawn_pos, SpriteFrameState *unused_sprite)
{
    ActorRecord *source = source_arg;
    u16 render_flags;
    ObjectNodeHeader *effect;
    SpriteFrameState *render_part;
    ObjectPosition *position;
    WireframeSphereBody *state;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (effect != 0) {
        state = NODE_BODY(effect);
        state->ticks_remaining = 0x4A;
        state->source_timer = source->action_timer;
        state->angular_progress = 0;
        effect->update_callback = build_animated_spherical_wireframe;
        source_arg = project_sprite_chain;
        register_node(effect, source_arg);
        render_part = effect->sprite;
        render_flags = render_part->flags;
        render_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_part->flags = render_flags;
        render_part->tpage_abr = BLEND_ADD;
        render_flags |= SPRITE_HIDDEN;
        render_part->flags = render_flags;
        position = effect->position;
        position->x.v = spawn_pos->x.v;
        position->y.v = spawn_pos->y.v;
        position->z.v = spawn_pos->z.v + (-0x180000);
        render_part = effect->sprite;
        render_part->scale_x = render_part->scale_y = ONE;
        render_part->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_part->color.c.r = COLOR_NEUTRAL_LEVEL;
        render_part->color.c.g = COLOR_NEUTRAL_LEVEL;
    }
}

/* Stops movement and waits for dungeon activity to finish, then clears the callback and counts the new
 * action. */
void wait_for_arachne_activity(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    s32 kind = ARACHNE_STATE_REPLACEMENT;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    entity_data->action_callback.handler = wait_for_arachne_activity;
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
void fade_effect_to_neutral(MonsterTintTransition *entity, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GameWork *colors = &g_game_work;
    u16 elapsed_ticks;

    if (entity->phase == 0) {
        arachne_transition_sprite_source[0] = sprite->source;
        advance_sprite_animation_and_textures(sprite);

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(entity));
            entity->ticks = 0x10;
            entity->phase++;
        }

        elapsed_ticks = entity->ticks++;
        if ((elapsed_ticks & 7) == 0) {
            arachne_sprite_vertex_y_offset++;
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

/* Loads transition effects, fades the view tint, replaces the actor, and restores the new actor's facing. */
void advance_effect_sequence_and_restore_actor(ActorRecord *body, ObjectPosition *position,
    SpriteFrameState *sprite, ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 status;
    ActorEffectColor *target_color;
    GameWork *scene_color = &g_game_work;
    SpriteFrameState *model_sprite;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    ActorRecord *model;

    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(arachne_image_commands, arachne_image_load_done, 0);
        body->tail.scratch.common.unk_AC.halves.low = 0;
        body->action_phase++;
        actor->action_param = actor->facing;
        return;
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->facing);
        if (arachne_image_load_done[0] == 0 || direction != 2) {
            if (direction == 2) {
                return;
            }
            actor->facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(arachne_image_commands, arachne_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, 0x04000AD4, 0x05000CC4);
        Control_CD(CdlSeekL, (void *)read_stream_cue_start_offset(), NULL);
        arachne_effect_load_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, arachne_effect_load_done);
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 0x10;
        body->action_phase++;
        create_wireframe_sphere_effect(body, position, sprite);
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = arachne_effect_load_done[0];
            body->action_timer = previous_ticks;
            if (status == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[lookup_masked_byte_table(actor)];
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

        node = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = fade_effect_to_neutral;
        register_node(node, project_arachne_sprite_chain);
        body->tail.scratch.arachne.effect = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        arachne_sprite_vertex_y_offset = -12;
        node->position->z.v = position->z.v;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = lookup_masked_byte_table(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, dungeon_resource_buffer
            + arachne_transition_effect_offsets[effect_index], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = body->tail.scratch.arachne.effect;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_timer = 0x10;
            body->action_phase++;
            decrement_monster_entry_count(actor->species, 3);
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
            unlink_entity_node(actor);
            node = NODE_HEADER(actor);
            /* Active node dispatch tests the sign bit of this callback word. */
            *(u32 *)&node->update_callback |= 0x80000000;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, arachne_transition_sprite_source[0],
            arachne_sprite_vertex_y_offset, &staged_spawn_count) == 0) {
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
    case ACTOR_REPLACE_LOAD_NEW:
        actor->target = advance_staged_entity_load(sprite, actor);
        if (actor->target == NULL) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        actor->target->facing = actor->facing;
        model = actor->target;
        model_sprite = NODE_HEADER(model)->sprite;
        direction = VIEW_DIRECTION(model->facing);
        direction_frames = model_sprite->frameTable;
        select_indirect_table_entry(model_sprite, direction_frames[direction], model_sprite->frame_index);
        model_sprite->flags &= ~SPRITE_FLIP_X;
    /* fallthrough */
    case ACTOR_REPLACE_FINISH:
        if (--body->action_timer > 0) {
            return;
        }
        actor->target->facing = actor->action_param;
        NODE_MARK_REMOVE(body);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->pending_turn_updates = 0;
        return;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_monster_actions_without_special_wait_on_level_up when it
 * returns positive.
 */
void finish_arachne_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}

/*
 * Runs propagate_actor_action_flag and installs dispatch_monster_actions_without_special_wait_on_level_up when it
 * returns positive.
 */
void finish_arachne_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (propagate_actor_action_flag(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
    }
}
