#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "dungeon/player/object/experience.h"
#include "dungeon/level/room_flags.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Actor creation and behavior, directional actions, and staged actor replacement effects. */
#include "shared/entity.h"
#include "dungeon/modules.h"
#include "shared/object_node.h"
#include "dungeon/modules/ovl_cc5000.h"
#include "shared/actor_action_flags.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "dungeon/effect/screen.h"
#include "shared/dungeon_height_query.h"
#include "engine/entity/effect_slots.h"
#include "slus.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "shared/disc_layout.h"
#include "dungeon/actor/animation.h"

ActorRecord *(*const cc5000_spawn_entry)(s16,s16,s16,s16) = spawn_block_slot_d;
void (*const cc5000_update_entry)(ActorRecord *,ObjectPosition *,SpriteFrameState *) = update_block_motion_and_facing_slot_d;

/* Links a sprite effect, stores its owner value, copies its position, and sets neutral color and scale. */
void init_neutral_sprite_effect_at_position(ObjectNodeHeader *object, ActorRecord *owner, ObjectPosition *source_coords)
{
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


/* Grows and brightens a rotating effect, then shrinks and fades it until its lifetime expires. */
void update_growing_rotating_fade_slot_d(ExpandShrinkEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *visual)
{
    s32 fade_brightness;
    u8 brightness;

    switch (effect->phase) {
    case 0:
        visual->scale_x += 0x258;
        visual->scale_y += 0x258;
        brightness = visual->color.c.b + 0xC;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = brightness;
        if (visual->scale_x < 0x1770) {
            break;
        }
        effect->phase++;
        break;
    case 1:
        visual->tpage_abr = BLEND_ADD;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = 0x50;
        effect->phase++;
        break;
    case 2:
        visual->tpage_abr = BLEND_ADD_QUARTER;
        effect->timer--;
        visual->scale_x -= 0x190;
        visual->scale_y -= 0x190;
        fade_brightness = (effect->timer << 7) /
                   effect->duration;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = fade_brightness;
        break;
    }

    visual->angle_z += 0x190;
    if (effect->timer <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates an actor at the supplied tile and height, selects its initial status, and installs its behavior. */
ActorRecord *spawn_block_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    s32 flags0;
    s32 flags1;
    ActorRecord *result;
    ObjectNodeHeader *object;
    ObjectPosition *part0;
    SpriteFrameState *part1;
    ActorRecord *result_copy;

    result = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        void *direction_frames;

        result = NODE_BODY(object);
        object->update_callback = update_block_motion_and_facing_slot_d;
        result->creature.species = MONSTER_BLOCK;
        register_node(object, project_sprite_chain);

        part0 = object->position;
        direction_frames = block_slot_d_direction_frames;
        part0->z.w.i = spawn_height;
        part1 = object->sprite;
        kind = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        part1->tile_y = tile_y;
        result_copy = result;
        part1->frameTable = direction_frames;
        part1->tile_x = tile_x;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            flags0 = result->creature.property_flags;
            flags1 = result->creature.state_flags;
            flags0 |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            flags1 |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            result->creature.property_flags = flags0;
            result->creature.state_flags = flags1;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            flags0 = result->creature.property_flags;
            flags1 = result->creature.state_flags;
            flags0 |= ACTOR_BASE_PLAYER_SIDE;
            flags1 |= ACTOR_PLAYER_SIDE;
            result->creature.property_flags = flags0;
            result->creature.state_flags = flags1;
        } else if ((spawn_flags & -4) == 0 &&
                   (result->creature.property_flags & ACTOR_RESIST_SLEEP) == 0 &&
                   (generate_random_value() & 1) != 0) {
            set_or_clear_actor_status_slot(result, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
            part1->frameTable = block_slot_d_sleep_direction_frames;
        }

        initialize_actor_sprite_and_animation(object, part0, part1, spawn_flags);
        result_copy->action_id = ACTOR_STATE_NONE;
        result_copy->route_room = -1;
        result_copy->action_callback.handler = dispatch_block_turn_actions_slot_d;
        try_move_actor_to_valid_position(result_copy, part0, part1, result);
    }
    return result;
}

/*
 * Runs actor behavior callbacks, updates facing and sprite tint, and advances motion with terrain
 * landing checks.
 */
void update_block_motion_and_facing_slot_d(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *actor = entity;
    s32 direction;
    s16 direction_copy;
    s16 old_direction;
    ActorActionHandler callback;
    u16 sprite_flags;
    s16 floor_height;
    s16 actor_height;
    s16 direction_index;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = entity->action_callback.handler;
        if (early_callback == dispatch_block_turn_actions_slot_d) {
            early_callback(entity, motion, sprite, entity);
        } else {
            entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    old_direction = entity->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, sprite, entity) != 0) {
        return;
    }

    callback = entity->action_callback.handler;
    if (callback != 0) {
        callback(entity, motion, sprite, entity);
    }

    block_slot_d_callbacks[entity->action_id](entity, motion, sprite, entity);

    if (old_direction != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite, entity);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(entity->creature.facing);
        direction_index = direction;
        direction_copy = direction;

        if (entity->sprite_direction != direction_index) {
            u8 *tile_map = sprite->frameTable;
            if (tile_map != 0) {
                set_sprite_group_frame(sprite, tile_map[direction_index], sprite->frame_index);
            }
            entity->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_copy] != 0) {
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
                              actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            actor_height = actor->creature.ground_height;
            if (entity->height_offset.parts.high + actor_height < floor_height) {
                actor->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= actor_height) {
                    entity->height_offset.value = 0;
                } else {
                    entity->height_offset.parts.high = floor_height - actor->creature.ground_height;
                }

                motion->velocity_z.v = 0;
                actor->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
            }
            if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
                actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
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

    motion->z.w.i =
        actor->creature.ground_height + entity->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;

}


/* Dispatches actor movement, attacks, spells, and status handling from dungeon flags and queued actions. */
void dispatch_block_turn_actions_slot_d(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 terrain_flags;
    u8 *frames;
    s8 room;
    s32 actor_flags;
    u16 flags;
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_block_path_slot_d(body, motion, sprite, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, motion, sprite, actor);
        if (sprite->frameTable == block_slot_d_sleep_direction_frames) return;
        SELECT_VIEW_FRAMES(sprite, block_slot_d_reset_direction_frames, actor->creature.facing);
        return;
    }
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == block_slot_d_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, motion, sprite, block_slot_d_reset_direction_frames) != 0) return;
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, motion, sprite, actor);
            return;
        }
        if (body->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != block_slot_d_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, block_slot_d_direction_frames, actor->creature.facing);
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }
        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0 && apply_healing_or_begin_recoil(body, motion, sprite, block_slot_d_hurt_direction_frames) != 0) return;
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, motion, sprite, actor);
            update_block_parent_motion_slot_d(body, motion, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0 && apply_pending_actor_level_up(body, motion, sprite, actor) != 0)
            begin_block_replacement_slot_d(body, motion, sprite, actor);
    }
    room = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room;
    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y) {
            choose_block_move_slot_d(body, motion, sprite, actor);
            return;
        }
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if ((!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) || move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) == 0)
                && resolve_block_turn_choice_slot_d(body, motion, sprite, 0) != 0) {
                flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
                actor->creature.action_flags = flags;
                if (!(flags & ACTOR_ACTION_PENDING)) {
                    choose_block_move_slot_d(body, motion, sprite, actor);
                    return;
                }
            } else return;
        }
        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK: case TURN_ACTION_SPECIAL:
            if (try_begin_block_attack_slot_d(body, motion, sprite, actor) == 0)
                begin_block_attack_slot_d(body, motion, sprite, actor);
            return;
        case TURN_ACTION_COMBINED_1: case TURN_ACTION_COMBINED_2: case TURN_ACTION_COMBINED_3:
            actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &terrain_flags);
            if (primary_actor_record->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, motion, sprite, block_slot_d_spell_direction_frames, dispatch_block_turn_actions_slot_d);
                return;
            }
         /* Without an attack of the player the combined action waits, as TURN_ACTION_WAIT does. */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;
        case TURN_ACTION_ABILITY_1: case TURN_ACTION_ABILITY_2: case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, motion, sprite, block_slot_d_spell_direction_frames, dispatch_block_turn_actions_slot_d);
            return;
        default:
            choose_block_move_slot_d(body, motion, sprite, actor);
            return;
        }
    }
    actor_flags = actor->creature.state_flags;
    if (!(actor_flags & ACTOR_PLAYER_SIDE) && (room < 0 || !(dungeon_rooms[room].flags & ROOM_HOLY_BEAM)) && !(actor_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
        if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) != 0)
            actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &terrain_flags);
    }
    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) || (sprite->flags & SPRITE_UPDATED_THIS_FRAME)) return;
    frames = block_slot_d_direction_frames;
    if (sprite->frameTable == frames) return;
    SELECT_VIEW_FRAMES(sprite, frames, actor->creature.facing);
}

/* Advances an actor along stored path tiles, updates tile occupancy, and selects walk or hop animation. */
void advance_block_path_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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

    if (sprite->frameTable != block_slot_d_move_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, block_slot_d_move_direction_frames, actor->creature.facing);
    }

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
                begin_block_hop_slot_d(body, position, sprite, actor);
                body->action_data.halves.low = move_result;
            } else {
                body->action_id = ACTOR_STATE_WALK;
            }
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
    } else {
        if (result_code == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_block_hop_slot_d(body, position, sprite, actor);
            body->action_data.halves.low = move_result;
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
    }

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

/* Chooses a clear movement direction, records the previous tile, and updates occupancy and turn counters. */
void choose_block_move_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    u16 dungeon_flags = g_dungeon_status.flags;
    s32 limit_detour = 0;
    s16 detour_check;
    s32 actor_flags;
    s32 trial_angle;
    s32 current_angle;
    u16 turn_flags;
    s16 turn_index;
    s16 *turn_table;
    s32 step_offset;
    ActorRecord *blocker;

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor_data->creature.movement_queue_state >= 0) {
        if (actor_data->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_begin_block_attack_slot_d(body, position, sprite, actor_data) == 0) {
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
                current_angle = (u16)actor_data->creature.facing + ((generate_random_value() & 7) << 9);
                actor_data->creature.facing = current_angle;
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
                u16 *turn_flags_ptr;
                target_x = reference_tile_object.tile_x +
                    (u16)dir_step_x[(actor_data->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];
                target_y = reference_tile_object.tile_y +
                    (u16)dir_step_y[(actor_data->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];

                if (sprite->tile_x == (u16)target_x &&
                    sprite->tile_y == (u16)target_y) {
                    actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                turn_flags_ptr = &body->action_state_flags;
                target_angle = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    target_x, target_y, turn_flags_ptr);
                actor_data->creature.facing = target_angle;
                if (check_movement_clearance_and_height(target_angle, sprite, actor_data, HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor_data->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, turn_flags_ptr);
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
        current_angle = actor_data->creature.facing;
        if (turn_flags & ACTION_FACING_ROUNDED_UP) {
            trial_angle = current_angle - turn_table[turn_index];
        } else {
            trial_angle = current_angle + turn_table[turn_index];
        }

        if (check_movement_clearance_and_height(trial_angle, sprite, actor_data, HEIGHT_STEP) > MOVE_BLOCKED) {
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
            (reference_tile_object.tile_x != sprite->tile_x || reference_tile_object.tile_y != sprite->tile_y)) {
            if (move_actor_after_in_turn_order(actor_data,
                    NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
    }

    if (turn_index >= DIRECTION_COUNT) {
        actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
        actor_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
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

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, and selects the local eight-way sprite frame table
 * using actor facing relative to the camera.
 */
void begin_block_hop_slot_d(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *render_state, ActorRecord *entity) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    SELECT_VIEW_FRAMES(render_state, block_slot_d_hop_start_direction_frames, entity->creature.facing);
}

/* Starts a directional attack on a compatible nearby actor when height and dungeon activity allow it. */
s16 try_begin_block_attack_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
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

    neighbor = probe_directional_neighbor(actor, sprite->tile_x,
                           sprite->tile_y, actor->creature.facing);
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
        SELECT_VIEW_FRAMES(sprite, block_slot_d_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
        return 1;
    }
    return -1;
}

/* Claims the actor action slot and starts a directional attack when dungeon activity allows it. */
void begin_block_attack_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(dungeon_status_flags_alias & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(entity) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(entity) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(render_state, block_slot_d_direction_frames, entity->creature.facing);
            entity->creature.pending_turn_updates--;
            prepare_directional_attack(entity, render_state, entity->creature.facing, 1, 0);
            entity->creature.accuracy = ACCURACY_NORMAL;
            entity->creature.attack_bonus = 0;
        }
    }
}

/* Checks actor proximity and dungeon activity, dispatching movement or reporting readiness for an action. */
s16 resolve_block_turn_choice_slot_d(struct ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;

    state_type = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_state_arg != 0) {
        choose_block_move_slot_d(entity, position, sprite, entity);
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
        choose_block_move_slot_d(entity, position, sprite, entity);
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
 * When tile movement finishes, spends MP and advances status timers; installs the turn-action
 * dispatcher and clears its counter only after a positive signed floor-trap check. /
 */
void finish_block_tile_move_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    if (update_actor_movement_to_tile(body, position, render_state, entity) != 0) {
        spend_actor_mp(entity, MP_PER_STEP_OR_WAIT);
        advance_status_timers(entity);
        if (check_actor_floor_trap(render_state, entity) > 0) {
            body->action_callback.handler = dispatch_block_turn_actions_slot_d;
            body->height_offset.value = 0;
        }
    }
}

/* Animates a hop to the actor tile, spends MP, advances status timers, and checks for floor traps. */
void update_block_hop_slot_d(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 facing_output;
    s32 move_frames;
    s16 height_frame;
    s32 actor_flags;
    s32 scaled_height_delta;
    s32 move_value;
    s32 move_operand;
    u16 timer_or_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, block_slot_d_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
        body->action_data.halves.high = sample_terrain_surface_height(tile_center(sprite->tile_x),
            tile_center(sprite->tile_y), actor->creature.ground_height - HEIGHT_STEP);
        body->tail.scratch.block.saved_height = motion->z.w.i;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        move_frames = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (move_frames != 0) {
            move_value = sprite->tile_x;
            move_operand = motion->x.w.i;
            move_value <<= TILE_SHIFT;
            move_operand -= TILE_SIZE / 2;
            move_value = ((move_value - move_operand) << 0x10) / move_frames;
            move_operand = motion->y.w.i;
            motion->velocity_x.v = move_value;
            move_value = sprite->tile_y;
            move_operand -= TILE_SIZE / 2;
            move_value <<= TILE_SHIFT;
            move_value -= move_operand;
            move_operand = body->action_count;
            move_value = (move_value << 0x10) / move_operand;
            motion->velocity_y.v = move_value;
            if (body->action_data.halves.low == 3) {
                body->action_work.height = (0 - rsin(body->action_count * 0x155))
                    << 9;
                body->height_offset.value += body->action_work.height;
            } else {
                motion->velocity_z.v = 0;
                height_frame = body->action_count;
                switch (height_frame) {
                case 6:
                    body->height_offset.value = -0x20000 - ((body->action_data.halves.high
                        - body->tail.scratch.block.saved_height) << 0x10);
                    actor->creature.state_flags &= ~ACTOR_GROUNDED;
                    break;
                case 5:
                    body->height_offset.value = 0 - ((body->action_data.halves.high
                        - body->tail.scratch.block.saved_height) << 0x10);
                    actor->creature.state_flags &= ~ACTOR_GROUNDED;
                    break;
                case 4:
                    scaled_height_delta = (body->action_data.halves.high
                        - body->tail.scratch.block.saved_height) * 3;
                    body->height_offset.value = 0 - ((scaled_height_delta / 4) << 0x10);
                    actor->creature.state_flags &= ~ACTOR_GROUNDED;
                    break;
                case 3:
                    body->height_offset.value = 0 - ((((body->action_data.halves.high
                        - body->tail.scratch.block.saved_height) * 2) / 5) << 0x10);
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
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, block_slot_d_landing_direction_frames, actor->creature.facing);
            start_camera_shake(4, 8);
            spawn_ground_burst_for_tile(motion);
            body->action_phase = ACTOR_HOP_RECOVER;
        }
        break;
    default:
        break;
    }
    body->action_timer--;
    if (body->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            timer_or_flags = actor->creature.action_flags;
            if (timer_or_flags & ACTOR_ACTION_PENDING) {
                actor->creature.action_flags = timer_or_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_output);
            }
        }
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_block_turn_actions_slot_d;
            on_actor_status_updated(actor);
        }
    }
}

/*
 * Installs the local turn-action dispatcher after linked motion completes and the signed
 * floor-trap check returns positive.
 */
void finish_block_linked_motion_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
    }
}

/* Times an attack animation and sound, resolves its hit, then spends MP and advances status timers. */
void update_block_attack_slot_d(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
                        /* fall through */
    case ACTOR_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, block_slot_d_attack_direction_frames, actor->creature.facing);
        body->action_timer = 0; body->action_phase++;
        return;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer == 7 || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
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
            body->action_callback.handler = dispatch_block_turn_actions_slot_d;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}

/* Selects a queued spell and target, creates its visual effect, and waits for animation and CD completion. */
void update_block_spell_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
    ActorRecord *actor)
{
    ActorAbility *part;
    ObjectNodeHeader *spawned;
    s8 alternate = 0;

    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                alternate = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                part = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                alternate = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                part = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                alternate = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                part = &actor->creature.abilities[0];
                break;
            default:
                part = 0;
                break;
            }
        } else {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                part = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                part = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                part = &actor->creature.abilities[0];
                break;
            default:
                part = 0;
                break;
            }
        }

        if (part->id != 0) {
            ActorRecord *target_actor;
            SpriteFrameState *target_entity;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (alternate) {
                actor->creature.target = target_actor = primary_actor_record;
                target_entity = NODE_HEADER(target_actor)->sprite;
                actor->creature.target_tile_x = target_entity->tile_x;
                actor->creature.target_tile_y = target_entity->tile_y;
            } else if (spell_definitions[part->id].aim == SPELL_AIM_TARGET) {
                if ((target_actor = actor->creature.target) != 0) {
                    target_entity = NODE_HEADER(target_actor)->sprite;
                    actor->creature.target_tile_x = target_entity->tile_x;
                    actor->creature.target_tile_y = target_entity->tile_y;
                }
            } else {
                s32 target_x;
                s32 target_y;

                actor->creature.target =
                    scan_actor_along_heading(actor, sprite->tile_x,
                                  sprite->tile_y,
                                  actor->creature.facing, SPELL_CAST_SCAN_TILES);
                target_x = abs(actor->creature.target_tile_x);
                target_y = abs(actor->creature.target_tile_y);
                actor->creature.target_tile_x = target_x;
                actor->creature.target_tile_y = target_y;
            }

            if (create_actor_spell_effect(actor, part, alternate, &body->action_state_flags) != 0) {
                body->action_phase++;
            }
        } else {
            ActorRecord *active_actor;

            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x,
                          sprite->tile_y);
            active_actor = primary_actor_record;
            g_dungeon_status.active_actor = 0;
            (active_actor->action_data.halves.high)--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_callback.handler = dispatch_block_turn_actions_slot_d;
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        break;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            break;
        }

        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        spawned = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (spawned != 0) {
            ExpandShrinkEffectBody *transform;
            ObjectPosition *node;
            SpriteFrameState *frame_state;

            init_neutral_sprite_effect_at_position(spawned, body, position);
            transform = NODE_BODY(spawned);
            transform->timer = 10;
            transform->duration = 10;
            node = spawned->position;
            spawned->update_callback = update_growing_rotating_fade_slot_d;
            node->z.w.i -= 0x1E;
            frame_state = spawned->sprite;
            frame_state->tpage_abr = BLEND_ADD_QUARTER;
            frame_state->depth_bias = 6;
            frame_state->scale_y = 0;
            frame_state->scale_x = 0;
            frame_state->color.c.b = 0;
            frame_state->color.c.g = 0;
            frame_state->color.c.r = 0;
            transform->sprite_source = block_slot_d_spell_sprite_source;
            frame_state->source = &transform->sprite_source;
        }
        play_sound_if_enabled(AUDIO_SPELL_CAST);
        break;

    case ACTOR_HELD_SPELL_RELEASE:
        if ((sprite->frame_index == 5 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_timer = 0x20;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            body->action_phase++;
        }
        break;

    case ACTOR_HELD_SPELL_FINISH:
        if (g_dungeon_status.active_actor == 0) {
            body->action_timer = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x,
                      sprite->tile_y);
        if (sprite->frameTable != block_slot_d_direction_frames) {
            s32 direction;

            sprite->frameTable = block_slot_d_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, block_slot_d_direction_frames[direction & DIRECTION_MASK], 0);
        }
        if (g_dungeon_status.active_actor != 0) {
            break;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        break;
    }
}

/* Applies the actor value change, emits impact visuals, and returns to normal behavior after the timed
   reaction. */
void update_block_recoil_slot_d(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 wait_ticks;
    ActorActionHandler next_script;

    switch (body->action_phase) {
    case ACTOR_RECOIL_IN_PLACE_HIT:
        apply_actor_hp_delta(entity);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        spawn_ground_burst_for_tile(motion);
        spawn_ground_burst_for_tile(motion);
        spawn_ground_burst_for_tile(motion);
        spawn_ground_burst_for_tile(motion);
        start_camera_shake(4, 6);
        body->action_phase++;
        if (entity->creature.hp != 0) {
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_timer = 0;
                body->action_phase = ACTOR_RECOIL_IN_PLACE_SETTLE;
                return;
            }
            wait_ticks = -1;
            if (entity->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP))
                wait_ticks = 8;
            body->action_timer = wait_ticks;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, block_slot_d_defeat_direction_frames);
            return;
        }
    /* fallthrough */
    case ACTOR_RECOIL_IN_PLACE_WAIT:
        if (body->action_timer > 0) {
            body->action_timer--;
        } else {
            if (sprite->flags & SPRITE_ANIM_DONE)
                body->action_timer = 0;
        }
        if (body->action_timer != 0)
            return;
        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, block_slot_d_defeat_direction_frames);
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
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        next_script = dispatch_block_turn_actions_slot_d;
        body->action_callback.handler = next_script;
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void update_block_defeat_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    update_actor_defeat_removal(body, position, render_state, entity);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_block_hop_shrink_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    update_actor_hop_and_shrink(body, position, render_state, entity);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_block_removal_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    advance_actor_removal(body, position, render_state, entity);
}

/*
 * Runs update_actor_hop_and_grow and installs dispatch_block_turn_actions_slot_d when it returns
 * nonzero.
 */
void finish_block_hop_grow_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    if (update_actor_hop_and_grow(body, position, render_state, entity) != 0) {
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
    }
}

/* Maintains the status-slot-1 animation, services pending actions, and restores behavior when the
   status clears. */
void update_sleeping_grounded_monster_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *status;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, block_slot_d_sleep_direction_frames, actor->creature.facing);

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
                if (apply_healing_or_begin_recoil(body, position, sprite, 0) != 0) {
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
                update_block_parent_motion_slot_d(body, position, sprite, actor);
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

            SELECT_VIEW_FRAMES(sprite, cc5000_status_frames, actor->creature.facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_callback.handler = dispatch_block_turn_actions_slot_d;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;

            body->action_phase++;
            return;
        }
        SELECT_VIEW_FRAMES(sprite, cc5000_status_frames, actor->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_callback.handler = dispatch_block_turn_actions_slot_d;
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

        body->action_callback.handler = dispatch_block_turn_actions_slot_d;

        return;
    }
}

/* Waits for actor MP to recover while servicing forced actions, then restores its regular animation
   and behavior. */
void wait_block_mp_recovery_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 entity_flags;
    s32 direction;
    DungeonGlobalStatus *shared_state;
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = block_slot_d_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, block_slot_d_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (entity->creature.mp != 0) {
            DungeonGlobalStatus *shared_counter;

            sprite->frameTable = cc5000_status_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, cc5000_status_frames[direction & DIRECTION_MASK], 0);
            shared_counter = &g_dungeon_status;
            shared_counter->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            shared_state = &g_dungeon_status;
            if (shared_state->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (entity->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, 0) != 0) {
                    return;
                }
            }
            if (has_pending_actor_or_turn_action(entity) != 0) {
                return;
            }
            entity_flags = entity->creature.state_flags;
            if (entity_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, entity);
                return;
            }
            if (entity_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, entity);
                update_block_parent_motion_slot_d(body, position, sprite, entity);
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
                update_actor_status_and_mp(entity);
            } else {
                update_actor_status_and_mp(entity);
            }
            on_actor_status_updated(entity);
            if (entity->creature.mp == 0) {
                return;
            }
            sprite->frameTable = cc5000_status_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, cc5000_status_frames[direction & DIRECTION_MASK], 0);
            shared_state->activity_counts.parts.pending_action_count++;
        }
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;

        return;
    default:
        return;
    }
}

/*
 * Follows the carrier while the actor is lifted, swapping the alternate frames back if it is awake and has MP. Once
 * set down, resumes its turn actions if the floor trap check is positive.
 */
void update_block_parent_motion_slot_d(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, motion, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = dispatch_block_turn_actions_slot_d;
    } else if (sprite->frameTable == block_slot_d_sleep_direction_frames && !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, block_slot_d_move_direction_frames, actor->creature.facing);
    }
}

/*
 * Installs the local turn-action dispatcher after thrown travel completes and the signed
 * floor-trap check returns positive.
 */
void finish_block_thrown_travel_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_block_turn_actions_slot_d when it
 * returns nonzero.
 */
void finish_block_terrain_move_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    if (interpolate_actor_to_terrain_tile(body, position, render_state, entity) != 0) {
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
    }
}

/*
 * Runs update_actor_random_warp and installs dispatch_block_turn_actions_slot_d when it returns
 * nonzero.
 */
void update_block_random_warp_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    if (update_actor_random_warp(body, position, render_state, entity) != 0) {
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
    }
}

/* Runs update_actor_fade_in and installs dispatch_block_turn_actions_slot_d when it returns nonzero. */
void finish_block_fade_in_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity) {
    if (update_actor_fade_in(body, position, render_state) != 0) {
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
    }
}

/* Spins a sprite and scales its RGB values by the remaining lifetime, removing it when the timer expires. */
void spin_and_fade_gray_sprite_slot_d(TimedPrimitiveFade *effect, s32 unused, SpriteFrameState *sprite)
{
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

/* Creates a randomly rotated gray sprite with the requested scale and a five-update fade. */
void create_gray_fading_sprite_slot_d(RadialBandSegment *unused_context, ObjectPosition *source_pos, SpriteFrameState *unused_sprite, s16 scale)
{
    ObjectNodeHeader *effect;
    TimedPrimitiveFade *effect_part;
    SpriteFrameState *effect_data;
    ObjectPosition *effect_pos;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        effect_part = NODE_BODY(effect);
        effect_part->ticks = 5;
        effect->update_callback = spin_and_fade_gray_sprite_slot_d;
        register_node(effect, project_sprite_chain);
        effect_data = effect->sprite;
        effect_data->tpage_abr = BLEND_ADD_QUARTER;
        effect_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_pos = effect->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i - 0x28;
        effect_data = effect->sprite;
        effect_data->depth_bias = 6;
        effect_data->scale_x = effect_data->scale_y = scale;
        effect_part->green = 0x30;
        effect_part->blue = 0x30;
        effect_part->red = 0x30;
        effect_data->color.c.b = 0x30;
        effect_data->color.c.g = 0x30;
        effect_data->color.c.r = 0x30;
        effect_data->angle_z = rand() & ANGLE_MASK;
        effect_part->sprite_source = block_slot_d_gray_sprite_source;
        effect_data->source = &effect_part->sprite_source;
    }
}

/* Transforms four colored vertices and queues a visible shaded quad with the requested depth bias. */
void draw_shaded_effect_quad_slot_d(RadialBandSegment *quad, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    GpuContext *render_state;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    POLY_G4 *packet;
    u8 *texture;
    s32 ot_index;
    u16 render_flags;
    u8 texture_flags;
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
    SetDrawMode(mode, 0, 0, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0), 0);

    addPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);

    render_state = g_game_work.draw_buffer;
    packet = render_state->packetCursor;
    render_state->packetCursor = packet + 1;

    scratch->vertices[0].vx = quad->vertices[0].x;
    scratch->vertices[1].vx = quad->vertices[1].x;
    scratch->vertices[2].vx = quad->vertices[2].x;
    scratch->vertices[3].vx = quad->vertices[3].x;
    scratch->vertices[0].vy = quad->vertices[0].y;
    scratch->vertices[1].vy = quad->vertices[1].y;
    scratch->vertices[2].vy = quad->vertices[2].y;
    scratch->vertices[3].vy = quad->vertices[3].y;
    scratch->vertices[0].vz = quad->vertices[0].z;
    scratch->vertices[1].vz = quad->vertices[1].z;
    scratch->vertices[2].vz = quad->vertices[2].z;
    scratch->vertices[3].vz = quad->vertices[3].z;

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                             &scratch->vertices[2], &scratch->vertices[3],
                             (s32 *)&packet->x0, (s32 *)&packet->x1,
                             (s32 *)&packet->x2, (s32 *)&packet->x3,
                             &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
            SPRITE_ON_SCREEN(packet->x1, packet->y1) |
            SPRITE_ON_SCREEN(packet->x2, packet->y2) |
            SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
            sprite->flags &= ~SPRITE_OFFSCREEN;
            texture_flags = texture[1];
            sprite->color.c.code = texture_flags;
            render_flags = scratch->render_flags;
            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                sprite->color.c.code = (render_flags & SPRITE_SEMI_TRANS) ?
                    (texture_flags | 2) : (texture_flags & 0xFD);
            }

            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red0 = quad->vertex_colors[0].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red1 = quad->vertex_colors[1].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red2 = quad->vertex_colors[2].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red3 = quad->vertex_colors[3].word;
            SetPolyG4(packet);
            packet->code |= GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode = render_state_ptr->draw_buffer->packetCursor;
            render_state_ptr->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 0, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), 0);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }

    PopMatrix();
}

/* Draws each effect in the linked list using its position and color records. */
s32 draw_linked_effect_quads_slot_d(RadialBandSegment *point, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    for (;;) {
        draw_shaded_effect_quad_slot_d(point, position, sprite, 0);
        next = NODE_HEADER(point)->chain_next;
        point = NODE_BODY(next);
        if (next == 0) break;
        position = next->position;
        sprite = next->sprite;
    }
    return 0;
}

/* Brightens and flashes a segmented effect, emits a sprite burst, then moves and fades the segments. */
void update_flashing_effect_segment_slot_d(RadialBandSegment *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 red;
    s16 burst_index;
    s16 age;
    u8 green;
    u8 blue;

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
        if (effect->age >= 0x22) {
            effect->phase++;
        }
        break;
    case RADIAL_BAND_HOLD:
        if (effect->segment < 4) {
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

        if (effect->ticks_left < 0x0C) {
            effect->phase++;
            effect->velocity_x = (effect->vertices[0].x + effect->vertices[3].x) << 15;
            effect->velocity_y = (effect->vertices[0].y + effect->vertices[3].y) << 15;
            effect->velocity_z = (effect->vertices[0].z + effect->vertices[3].z + 0x40) << 15;
            if (effect->segment == 0) {
                for (burst_index = 1; burst_index < 8; burst_index++) {
                    create_gray_fading_sprite_slot_d(effect, position, sprite, (burst_index << 26) >> 16);
                }
            }
        }
        break;
    case RADIAL_BAND_FADE_OUT:
        blue = (effect->base_r * effect->ticks_left) / 10;
        effect->vertex_colors[3].c.b = blue;
        effect->vertex_colors[2].c.b = blue;
        effect->vertex_colors[1].c.b = blue;
        effect->vertex_colors[0].c.b = blue;
        effect->vertex_colors[3].c.g = blue;
        effect->vertex_colors[2].c.g = blue;
        effect->vertex_colors[1].c.g = blue;
        effect->vertex_colors[0].c.g = blue;
        effect->vertex_colors[3].c.r = blue;
        effect->vertex_colors[2].c.r = blue;
        effect->vertex_colors[1].c.r = blue;
        effect->vertex_colors[0].c.r = blue;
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

/* Creates three rings of eight shaded effect segments with staggered brightness timing. */
void create_segmented_effect_rings_slot_d(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite) {
    s16 band;
    s32 shade_offset;

    actor->action_data.halves.low = 0;
    band = 0;

    do {
        s16 next_band;
        s32 band_index;
        s16 segment;

        band_index = band;
        segment = 0;
        shade_offset = band_index * 0x10;

        do {
            s32 segment_step;
            s16 end_radius = 0;
            s16 start_radius = 0;
            s32 last_band;
            ObjectNodeHeader *effect;

            if (band_index == 0) {
                start_radius = 0x18;
            }

            last_band = 2;
            if (band_index == 1) {
                start_radius = 0x18;
                end_radius = 0x18;
            }
            if (band_index == last_band) {
                start_radius = 0;
                end_radius = 0x18;
            }

            effect = allocate_flagged_object_node(NODE_WITH_SPRITE);
            if (effect != 0) {
                s32 segment_index;
                u8 *template_data;
                s16 end_radius_copy;
                u32 trig_angle;
                s32 trig_value;
                s32 product;
                s32 last_band_z;
                s16 end_z;
                s16 start_z;
                SpriteFrameState *render_state;
                RadialBandSegment *effect_data;
                ObjectPosition *position;
                s16 init_value;
                s16 angle_index;
                s32 start_angle;
                s32 end_angle;

                effect_data = NODE_BODY(effect);

                effect_data->ticks_left = 0x42;
                init_value = 0x17;
                effect_data->age = 0;
                effect_data->segment = segment;

                effect_data->fade_in_delay =
                    init_value - actor->action_data.halves.low;
                effect->update_callback = update_flashing_effect_segment_slot_d;
                register_node(effect, draw_linked_effect_quads_slot_d);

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

                effect_data->base_r =
                    (rand() & 0x1F) + 0x10 + shade_offset;
                effect_data->base_g =
                    (rand() & 0x1F) + 0x10 + shade_offset;
                effect_data->base_b =
                    (rand() & 0x1F) + 0x10 + shade_offset;

                segment_index = segment;

                if ((segment_index == 1) || (segment_index == 6)) {
                    effect_data->base_r += 0x0A;
                    effect_data->base_g += 0x0A;
                    effect_data->base_b += 0x0A;
                }
                if ((segment == 2) || (segment == 5)) {
                    effect_data->base_r += 0x14;
                    effect_data->base_g += 0x14;
                    effect_data->base_b += 0x14;
                }
                if (segment >= 3 && segment <= 4) {
                    effect_data->base_r += 0x1E;
                    effect_data->base_g += 0x1E;
                    effect_data->base_b += 0x1E;
                }

                template_data = block_slot_d_ring_segment_source;
                __builtin_memcpy(effect_data->sprite_source, template_data, sizeof(effect_data->sprite_source));

                angle_index = segment;
                end_angle = (angle_index + 1) << 9;
                trig_angle = end_angle;
                render_state->source = effect_data->sprite_source;

                product = start_radius * rcos(trig_angle);
                start_angle = angle_index << 9;
                last_band = product >> 12;
                effect_data->vertices[0].x = last_band;
                product = start_radius * rcos(start_angle);
                last_band = product >> 12;
                effect_data->vertices[1].x = last_band;
                trig_value = rcos(end_angle);
                end_radius_copy = end_radius;
                product = end_radius_copy * trig_value;
                last_band = product >> 12;
                effect_data->vertices[2].x = last_band;
                product = end_radius_copy * rcos(start_angle);
                last_band = product >> 12;
                effect_data->vertices[3].x = last_band;
                product = start_radius * rsin(end_angle);
                last_band = product >> 12;
                effect_data->vertices[0].y = last_band;
                product = start_radius * rsin(start_angle);
                last_band = product >> 12;
                effect_data->vertices[1].y = last_band;
                product = end_radius_copy * rsin(end_angle);
                last_band = product >> 12;
                effect_data->vertices[2].y = last_band;
                product = end_radius_copy * rsin(start_angle);
                last_band = product >> 12;
                effect_data->vertices[3].y = last_band;

                end_z = 0;
                start_z = end_z;

                if (band_index == 0) {
                    start_z = -0x14;
                }

                last_band_z = 2;
                if (band_index == 1) {
                    start_z = -0x2E;
                    end_z = -0x14;
                }
                if (band_index == last_band_z) {
                    start_z = -0x42;
                    end_z = -0x2E;
                }
                effect_data->vertices[0].z = effect_data->vertices[1].z = start_z;
                effect_data->vertices[2].z = effect_data->vertices[3].z = end_z;
            }

            segment++;
            segment_step = segment;
            segment_step = segment_step < 8; actor->action_data.halves.low++;
            if (segment_step) {
                continue;
            }
            break;
        } while (1);

        next_band = band + 1;
        band = next_band;
        if (next_band >= 3) {
            break;
        }
    } while (1);
}

/* Starts MONSTER_STATE_REPLACEMENT once pending dungeon activity allows it, clearing the actor movement and turn state. */
void begin_block_replacement_slot_d(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_render_state, ActorRecord *entity) {
    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
    body->action_callback.handler = begin_block_replacement_slot_d;
    body->action_id = MONSTER_STATE_REPLACEMENT;
    body->action_phase = 0;
    entity->creature.pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(entity) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = MONSTER_STATE_REPLACEMENT;
        body->action_phase = 0;
        entity_load_phase = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* Waits for sprite animation to finish, then restores the scene tint over 16 updates and removes the
   effect. */
void restore_scene_tint_slot_d(MonsterTintTransition *task, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GameWork *fade_state = &g_game_work;

    if (task->phase == 0) {
        block_slot_d_replacement_source_word = sprite->source;
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(task));
            task->ticks = 0x10;
            task->phase++;
            return;
        }
    } else {
        fade_state->view.tint.parts.r +=
            (COLOR_NEUTRAL_LEVEL - fade_state->view.tint.parts.r) / task->ticks;
        fade_state->view.tint.parts.g +=
            (COLOR_NEUTRAL_LEVEL - fade_state->view.tint.parts.g) / task->ticks;
        fade_state->view.tint.parts.b +=
            (COLOR_NEUTRAL_LEVEL - fade_state->view.tint.parts.b) / task->ticks;

        task->ticks--;
        if (task->ticks <= 0) {
            NODE_MARK_REMOVE(task);
        }
    }
}

/* Coordinates actor replacement with CD loads, scene tint, segmented visuals, and actor-list updates. */
void update_block_replacement_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        run_cd_image_commands(&block_slot_d_image_commands, &block_slot_d_image_load_done, 0);
        body->action_data.halves.low = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (block_slot_d_image_load_done == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(&block_slot_d_image_commands, &block_slot_d_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        block_slot_d_cue_seek_done = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &block_slot_d_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 0x10;
        body->action_phase++;
        create_segmented_effect_rings_slot_d(body, position, sprite);
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = block_slot_d_cue_seek_done;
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

        node = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = restore_scene_tint_slot_d;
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
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, block_slot_d_replacement_effect_offsets[effect_index]
            + dungeon_resource_buffer.image_pack, 0);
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
        if (create_status_linked_render_effect(position, block_slot_d_replacement_source_word, block_slot_d_linked_effect_initial_state, &monster_replacement_complete) == 0) {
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
        if (actor->creature.target == NULL) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        actor->creature.target->creature.facing = actor->creature.facing;
        model = actor->creature.target;
        model_sprite = NODE_HEADER(model)->sprite;
        direction = VIEW_DIRECTION(model->creature.facing);
        direction_frames = model_sprite->frameTable;
        set_sprite_group_frame(model_sprite, direction_frames[direction], model_sprite->frame_index);
        model_sprite->flags &= ~SPRITE_FLIP_X;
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
 * Runs resolve_actor_floor_trap_once and installs dispatch_block_turn_actions_slot_d when it
 * returns positive.
 */
void finish_block_floor_trap_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    if (resolve_actor_floor_trap_once(body, position, sprite, entity) > 0)
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
}

/*
 * Runs check_grounded_and_enable_hover and installs dispatch_block_turn_actions_slot_d when it returns
 * nonzero.
 */
void finish_block_action_flag_slot_d(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    if (check_grounded_and_enable_hover(body, position, sprite, entity) != 0)
        body->action_callback.handler = dispatch_block_turn_actions_slot_d;
}
