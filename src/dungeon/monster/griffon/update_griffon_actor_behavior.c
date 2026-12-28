#include "shared/direction.h"
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "shared/object_node.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Griffon actor spawning, movement, attacks, and sprite transition effects. */
#include "dungeon/monster/griffon.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "engine/cd.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state_ids.h"
#include "slus.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "dungeon/actor/animation.h"
#include "shared/disc_layout.h"
#include "dungeon/level/terrain_surface_height_api.h"

ActorRecord *(*const resource08_slot0_entry0)(s16 kind_flags, s16 tile_x, s16 tile_y, s16 part_id) = spawn_griffon;
void (*const resource08_slot0_entry1)(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite) = update_griffon_motion_and_facing;

/* Creates Griffon at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_griffon(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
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
        node->update_callback = update_griffon_motion_and_facing;
        actor->creature.species = MONSTER_GRIFFON;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = griffon_direction_frames;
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
                    sprite->frameTable = griffon_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = update_griffon_actor_behavior;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_griffon_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite)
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
    u8 *frame_table;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = entity->action_callback.handler;
        if (callback == update_griffon_actor_behavior) {
            call_self = entity;
            callback(call_self, motion, sprite, call_self);
            return;
        }
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    call_entity = entity;
    call_motion = motion;
    call_part = sprite;
    old_state = entity->creature.pending_turn_updates;
    call_self = entity;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_part, call_self) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != 0) {
        update_callback(entity, motion, sprite, entity);
    }
    griffon_behavior_handlers[entity->action_id](entity, motion, sprite, entity);

    if (old_state != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite, entity);
    }

    part_flags = sprite->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        state_or_direction = VIEW_DIRECTION(entity->creature.facing);
        direction_index = state_or_direction;
        direction_copy = state_or_direction;
        if (entity->sprite_direction != direction_copy) {
            frame_table = sprite->frameTable;
            if (frame_table != 0) {
                set_sprite_group_frame(sprite,
                              frame_table[direction_copy],
                              sprite->frame_index);
            }
            entity->sprite_direction = state_or_direction;
        }

        if (dir_sprite_flag[direction_index] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        if (!(entity_base->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        apply_actor_status_tint(entity_base->creature.state_flags, &sprite->color);
    } else {
        if (part_flags & SPRITE_ANIM_PAUSED) {
            new_part_flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            new_part_flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        sprite->flags = new_part_flags;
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
                               entity_base->creature.ground_height - HEIGHT_STEP));
        if (ground_height < TERRAIN_NO_FLOOR) {
            base_height = entity_base->creature.ground_height;
            if (entity->height_offset.parts.high + base_height < ground_height) {
                entity_base->creature.state_flags &= ~ACTOR_GROUNDED;
            } else if (ground_height >= base_height) {
                entity->height_offset.value = 0;
                motion->velocity_z.v = 0;
                entity_base->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
            } else {
                motion->velocity_z.v = 0;
                entity_base->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
                entity->height_offset.parts.high = ground_height - entity_base->creature.ground_height;
            }

            entity_flags = entity_base->creature.state_flags;
            if (entity_flags & ACTOR_REFRESH_GROUND) {
                entity_base->creature.state_flags = entity_flags & ~ACTOR_REFRESH_GROUND;
                ground_height = (sample_terrain_surface_height(tile_center(sprite->tile_x),
                    tile_center(sprite->tile_y),
                    entity_base->creature.ground_height - HEIGHT_STEP));
                entity->height_offset.parts.high +=
                    entity_base->creature.ground_height - ground_height;
                entity_base->creature.ground_height = ground_height;
            }
        } else {
            entity_base->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        entity_base->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    motion->z.w.i = entity_base->creature.ground_height + entity->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;

}

/* Selects movement, attacks, and spells from actor status and creates sprite effects during idle
 * animation. */
void update_griffon_actor_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *object, ActorRecord *actor_data) {
    void *anim_data;
    void *effect;
    ObjectNodeHeader *effect_node;
    ActorRecord *child;
    SpriteFrameState *sprite;
    s32 tint;
    SpriteSourceEntry *sprite_data;
    u16 distance;
    SVECTOR effect_offset;
    s8 room_id;
    u16 action_state;
    u8 *anim_table;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_griffon_stored_path(actor, position, object, actor_data);
        return;
    }

    if (actor_data->creature.mp == 0) {
        begin_actor_out_of_mp(actor, position, object, actor_data);
        if (object->frameTable == griffon_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(object, griffon_reset_direction_frames, actor_data->creature.facing);
        return;
    }

    if (actor_data->creature.state_flags & ACTOR_ASLEEP) {
        if (object->frameTable == griffon_sleep_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            actor_data->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(actor, position, object, griffon_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        u32 current_state;
        u32 idle_state;

        if (actor_data->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, object, actor_data);
            return;
        }

        current_state = actor->action_id;

        idle_state = ACTOR_STATE_NO_OP;
        if (current_state != idle_state) {
            anim_table = griffon_direction_frames;
            if (object->frameTable != anim_table) {
                SELECT_VIEW_FRAMES(object, anim_table, actor_data->creature.facing);
            }
            actor->action_id = idle_state;
        }

        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor_data->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, position, object, griffon_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor_data->creature.state_flags & ACTOR_LIFTED) {

            begin_carried_actor_state(actor, position, object, actor_data);
            update_griffon_parent_motion(actor, position, object, actor_data);
            SELECT_VIEW_FRAMES(object, griffon_frame_set_4, actor_data->creature.facing);
            return;
        }

        if (can_entity_gain_level(actor_data) != 0) {
            if (apply_pending_actor_level_up(actor, position, object, actor_data) != 0) {
                wait_to_begin_griffon_replacement(actor, position, object, actor_data);
            }
        }
    }

    room_id = ((s8)find_active_rect_containing_point(object->tile_x, object->tile_y));
    object->room_index = room_id;

    if (actor_data->creature.pending_turn_updates > 0) {

        if (actor_data->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if ((object->tile_x == reference_tile_object.tile_x && object->tile_y == reference_tile_object.tile_y)) {
            choose_griffon_move(actor, position, object, actor_data);
            return;
        }
        if (!(actor_data->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(actor_data,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_griffon_turn_choice(actor, position, object, 0) == 0) {
                return;
            }
            action_state = actor_data->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor_data->creature.action_flags = action_state;
            if (!(action_state & ACTOR_ACTION_PENDING)) {
                choose_griffon_move(actor, position, object, actor_data);
                return;
            }
        }

        action_state = actor_data->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_state) {

        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_griffon_attack(actor, position, object, actor_data) != 0) {
                return;
            }
            begin_griffon_attack(actor, position, object, actor_data);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            ActorRecord *player;
            s16 facing;

            facing = get_rounded_facing_and_rounding_flag(object->tile_x, object->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                &distance);
            player = primary_actor_record;
            actor_data->creature.facing = facing;
            if (player->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(actor, position, object, griffon_frame_set_4, update_griffon_actor_behavior);
                return;
            }
        }

        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor_data);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(actor, position, object, griffon_frame_set_4, update_griffon_actor_behavior);
            return;

        default:
            choose_griffon_move(actor, position, object, actor_data);
            return;
        }
    }

    if (!(actor_data->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) || !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor_data->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        object->tile_x, object->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor_data->creature.facing = get_rounded_facing_and_rounding_flag(object->tile_x, object->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                }
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (object->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }

    anim_table = griffon_direction_frames;
    if ((object->frameTable != anim_table) &&
        (object->frameTable != griffon_frame_set_4)) {
        SELECT_VIEW_FRAMES(object, anim_table, actor_data->creature.facing);
        actor->tail.scratch.griffon.animation_timer = 1;
    } else if (object->flags & SPRITE_ANIM_DONE) {
        u8 *facing_frames;
        s16 anim_timer = --actor->tail.scratch.griffon.animation_timer;
        if (anim_timer < 0) {
            actor->tail.scratch.griffon.animation_timer = (rand() & 0x1F) + 0x20;
        }
        if (actor->tail.scratch.griffon.animation_timer < 2) {
            object->frameTable = griffon_direction_frames;
        } else {
            object->frameTable = griffon_frame_set_4;
        }
        facing_frames = object->frameTable;
        select_sprite_entry(object,
            facing_frames[
                VIEW_DIRECTION(actor_data->creature.facing)],
            0);
    }

    if (!get_sprite_attachment_offset(object->source, object, &effect_offset, 1)) {
        return;
    }
    if (object->frameTable != griffon_direction_frames) {
        return;
    }

    effect = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    actor->action_work.effect_node = effect;
    /* The null check reuses the sprite register. */
    object = effect;
    effect_node = effect;
    if (object == 0) {
        return;
    }
    register_node(effect_node, project_sprite_chain);
    tint = COLOR_NEUTRAL;
    effect_node->update_callback = griffon_object_callback;
    effect_node->position->x.w.i =
        position->x.w.i + effect_offset.vx;
    effect_node->position->y.w.i =
        position->y.w.i + effect_offset.vy;
    effect_node->position->z.w.i =
        position->z.w.i + effect_offset.vz;
    sprite = effect_node->sprite;
    sprite_data = &secondary_sprite;
    child = NODE_BODY(effect_node);
    child->action_phase = 0;
    sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
    sprite->color.word = tint;
    sprite->frame_entry = sprite_data;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    anim_data = sprite_data->source;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    sprite->source = anim_data;
}


/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_griffon_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *entity, ActorRecord *actor) {
    s32 tile_mask;
    s16 move_result;
    s16 direction;
    s16 x;
    s32 y;
    s32 step_count;
    u8 new_x;
    u8 new_y;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    if (entity->frameTable != griffon_move_direction_frames) {
        SELECT_VIEW_FRAMES(entity, griffon_move_direction_frames, actor->creature.facing);
    }

    x = entity->tile_x;
    y = entity->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, tile_mask);

    direction = get_rounded_facing_and_rounding_flag(
        x,
        y,
        actor->creature.path_x[actor->creature.action_param],
        actor->creature.path_y[actor->creature.action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(direction, entity, actor, HEIGHT_STEP);

    entity->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    entity->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = entity->tile_x;
    new_y = entity->tile_y;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, tile_mask);
    actor->creature.facing = direction;

    if (move_result == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST)
        && !(entity->flags & SPRITE_OFFSCREEN)) {
        begin_griffon_hop_to_tile(body, position, entity, actor);
        body->action_callback.handler = 0;
    } else {
        body->action_id = ACTOR_STATE_WALK;
        body->action_callback.handler = 0;
    }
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
void choose_griffon_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
            try_griffon_attack(body, position, sprite, actor_data) == 0) {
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
                if (check_movement_clearance_and_height(target_angle, sprite, actor_data,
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

        if (check_movement_clearance_and_height(trial_angle, sprite, actor_data, HEIGHT_STEP) > MOVE_BLOCKED) {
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

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, and selects a camera-relative eight-way sprite entry
 * from griffon_step_direction_frames.
 */
void begin_griffon_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *display, ActorRecord *actor) {
    u8 *directionTable;

    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    directionTable = griffon_step_direction_frames;
    SELECT_VIEW_FRAMES(display, directionTable, actor->creature.facing);
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_griffon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        SELECT_VIEW_FRAMES(sprite, griffon_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
        return 1;
    }
    return -1;
}


/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_griffon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, griffon_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 resolve_griffon_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = choose_creature_action_unless_blocked(position, secondary_context, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_move != 0) {
        choose_griffon_move(entity, position, secondary_context, entity);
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
        choose_griffon_move(entity, position, secondary_context, entity);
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
 * Moves Griffon to its tile; on arrival spends MP, advances status timers and, unless a floor trap goes off, resumes
 * its behavior. Fast turns keep it on the ground.
 */
void finish_griffon_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = &update_griffon_actor_behavior;
        body->height_offset.value = 0;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = 0;
    }
}

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void hop_griffon_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height_offset;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 actor_flags;
    u16 direction_aux;
    DungeonGlobalStatus *global_base;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->tail.scratch.griffon.move_ticks = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->tail.scratch.griffon.move_ticks;
        body->height_offset.value -= body->action_data.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            pos_x = motion->x.w.i;
            target_x <<= TILE_SHIFT;
            pos_x -= TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = motion->y.w.i;
            pos_y -= TILE_SIZE / 2;
            motion->velocity_y.v =
                ((tile_origin(sprite->tile_y) - pos_y) << 16) /
                body->tail.scratch.griffon.move_ticks;

            body->action_data.height =
                (-rsin(body->tail.scratch.griffon.move_ticks * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }

        height_offset = body->height_offset.value;
        arc_offset = body->action_data.height;
        height_offset += arc_offset;
        next_move_ticks = --body->tail.scratch.griffon.move_ticks;
        body->height_offset.value = height_offset;
        if (next_move_ticks >= 0) {
            break;
        }

        body->height_offset.value = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_phase++;
        break;
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, griffon_landing_direction_frames, actor->creature.facing);

            body->action_phase++;
        }
        break;
    }
    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
    advance_status_timers(actor);

    global_base = &g_dungeon_status;
    if (global_base->activity_counts.parts.pending_movement_count != 0) {
        global_base->activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->creature.state_flags;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                &direction_aux);
        }
    }

    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_griffon_actor_behavior;
        on_actor_status_updated(actor);
    }
}

/*
 * Runs update_linked_actor_motion and installs update_griffon_actor_behavior only when it
 * succeeds and the signed floor-trap check returns positive.
 */
void finish_griffon_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}

/* ActorRecord.action_phase of the attack. */
enum GriffonAttackPhase {
    GRIFFON_ATTACK_BEGIN = 0, /* start backwards; off screen go to STRIKE, which then does the damage at once */
    GRIFFON_ATTACK_DRAW_BACK = 1, /* slow down, wait for the end of the frames */
    GRIFFON_ATTACK_WIND_UP = 2, /* wait for the end of the next frames */
    GRIFFON_ATTACK_STRIKE = 3, /* jump at the target, do the damage, return, spend MP, give control back */
};

/* Animates a backward step and forward attack, applies damage, then recenters the actor and spends MP. */
void advance_griffon_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_offset;
    s32 vertical_speed;

    switch (body->action_phase) {
    case GRIFFON_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = GRIFFON_ATTACK_STRIKE;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            return;
        }

        direction_offset = (FACING_DIRECTION(actor->creature.facing) + 4) % 8;
        motion->velocity_x.v =
            dir_step_x[direction_offset] * 3 << 16;
        motion->velocity_y.v =
            dir_step_y[direction_offset] * 3 << 16;
        motion->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, griffon_frame_set_4, actor->creature.facing);

        body->action_timer = 0; body->action_phase++;
        return;

    case GRIFFON_ATTACK_DRAW_BACK:
        motion->velocity_x.v -= motion->velocity_x.v >> 2;
        motion->velocity_y.v -= motion->velocity_y.v >> 2;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_attack_wind_up_direction_frames, actor->creature.facing);

        body->action_timer = 4; body->action_phase++;
        return;

    case GRIFFON_ATTACK_WIND_UP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        SELECT_VIEW_FRAMES(sprite, griffon_attack_strike_direction_frames, actor->creature.facing);
        body->action_timer = 0x14;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;

        body->action_phase++;
        return;

    case GRIFFON_ATTACK_STRIKE:
        vertical_speed = motion->velocity_z.v;
        body->action_timer--;
        if (body->action_timer < 12) {
            vertical_speed += 0x1400;
        } else {
            vertical_speed += 0x20000;
        }
        motion->velocity_z.v = vertical_speed;
        body->height_offset.value += vertical_speed;

        if (body->action_timer == 0x11) {
            direction_offset = FACING_DIRECTION(actor->creature.facing);
            motion->velocity_x.v = (dir_step_x[direction_offset] * 3 << 16) + ((dir_step_x[direction_offset] * 3 << 16) >> 2);
            motion->velocity_y.v = (dir_step_y[direction_offset] * 3 << 16) + ((dir_step_y[direction_offset] * 3 << 16) >> 2);
            motion->velocity_z.v = WORLD_UNITS(-9);
            body->height_offset.value = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        }

        if (((sprite->frame_index == 3) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
        }

        if (((sprite->frame_index == 5) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            motion->velocity_x.v =
                ((tile_center(sprite->tile_x) << 16) -
                 motion->x.v) / body->action_timer;
            motion->velocity_y.v =
                ((tile_center(sprite->tile_y) << 16) -
                 motion->y.v) / body->action_timer;
        }

        if ((body->action_timer > 0) &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_griffon_actor_behavior;
        g_dungeon_status.active_actor = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        actor_update_node_cursor = NODE_HEADER(actor);

        return;
    }
}

/* Starts a targeted spell with a two-row effect, then restores movement and status after the animation. */
void update_griffon_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR position;
    s16 is_special;
    ActorAbility *item_slot;
    ActorRecord *node;
    ActorRecord *active_object;

    is_special = 0;
    switch (body->action_phase) {
    case ACTOR_WIND_UP_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3: is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3: item_slot = &actor->creature.abilities[2]; break;
            case TURN_ACTION_COMBINED_2: is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2: item_slot = &actor->creature.abilities[1]; break;
            case TURN_ACTION_COMBINED_1: is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1: item_slot = &actor->creature.abilities[0]; break;
            default: item_slot = 0; break;
            }
        } else {
            s32 kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind) {
            case TURN_ACTION_ABILITY_3: item_slot = &actor->creature.abilities[2]; break;
            case TURN_ACTION_ABILITY_2: item_slot = &actor->creature.abilities[1]; break;
            case TURN_ACTION_ABILITY_1: item_slot = &actor->creature.abilities[0]; break;
            default: item_slot = 0; break;
            }
        }

        if (item_slot->id != 0) {
            s32 use_existing;
            SpriteFrameState *target_sprite;
            u32 item_def;


            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            use_existing = is_special;
            if (use_existing) {
                node = primary_actor_record;
                actor->creature.target = node;
                target_sprite = NODE_HEADER(node)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 item_id = item_slot->id;
                item_def = spell_definitions[item_id].aim;
                if (item_def == 2) {
                    node = actor->creature.target;
                    if (node != 0) {
                        target_sprite = NODE_HEADER(node)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;

                    }
                } else {


                    actor->creature.target = scan_actor_along_heading(
                        actor,
                        sprite->tile_x,
                        sprite->tile_y,
                        actor->creature.facing,
                        SPELL_CAST_SCAN_TILES);
                    actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                    actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
                }
            }


            position.vx = motion->x.w.i;
            position.vy = motion->y.w.i;
            position.vz = motion->z.w.i;
            if (create_actor_spell_effect(actor, item_slot, is_special, &body->action_state_flags)) {
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                play_sound_if_enabled(AUDIO_SPELL_CAST);
                create_two_row_object_group(&position, (item_slot->id - 1) % 3);
                body->action_phase++;
                return;
            }
            return;

        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        active_object = primary_actor_record;
        active_object->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_griffon_actor_behavior;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_WIND_UP_SPELL_WIND_UP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_spell_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_WIND_UP_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
                        /* fall through */

    case ACTOR_WIND_UP_SPELL_FINISH:
        if ((sprite->frame_index == 5 &&
            (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x10;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }

        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        if (sprite->frameTable != griffon_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, griffon_direction_frames, actor->creature.facing);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = update_griffon_actor_behavior;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates > 0) {
            actor->creature.pending_turn_updates--;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        break;

    default:
        break;
    }

}

/* Applies a value change and knockback, then returns the actor to its tile and restores movement. */
void update_griffon_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s16 move_timer;
    ObjectNodeHeader *owner_node;

    switch (body->action_phase) {
    case ACTOR_RECOIL_LONG_HIT:
        apply_actor_hp_delta(entity);
        motion->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(entity->creature.movement_facing)] << 15;
        motion->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(entity->creature.movement_facing)] << 15;
        body->action_phase++;

        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, griffon_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_LONG_SETTLE;
            return;
        }

        if (entity->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            move_timer = 8;
        } else {
            move_timer = -1;
        }
        body->action_timer = move_timer;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_LONG_SLIDE:
        motion->velocity_x.v +=
            dir_step_x[FACING_DIRECTION(entity->creature.movement_facing)] << 14;
        motion->velocity_y.v +=
            dir_step_y[FACING_DIRECTION(entity->creature.movement_facing)] << 14;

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
            begin_actor_defeat_with_frames(body, motion, sprite, griffon_defeat_direction_frames);
            return;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_hurt_direction_frames, entity->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_RECOIL_LONG_SLIDE_AGAIN:
        motion->velocity_x.v +=
            dir_step_x[FACING_DIRECTION(entity->creature.movement_facing)] << 14;
        motion->velocity_y.v +=
            dir_step_y[FACING_DIRECTION(entity->creature.movement_facing)] << 14;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, griffon_hurt_direction_frames, entity->creature.facing);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_LONG_SETTLE:
        move_timer = body->action_timer;
        if (move_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - current_x) << 15) / move_timer;
            target_y = tile_origin(sprite->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((target_y - current_y) << 15) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        motion->x.v = tile_center(sprite->tile_x) << 16;
        motion->y.v = tile_center(sprite->tile_y) << 16;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_griffon(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_defeat_removal(body, motion, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void shrink_hopping_griffon(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_hop_and_shrink(body, motion, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void advance_griffon_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    advance_actor_removal(body, motion, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs update_griffon_actor_behavior when it returns
 * nonzero.
 */
void finish_griffon_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}

/* Waits for a status effect to clear, updates actor status and activity counts, then restores movement. */
void update_sleeping_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status;
    s32 actor_flags;
    DungeonGlobalStatus *dungeon_counters;
    DungeonGlobalStatus *dungeon_counters_2;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, griffon_sleep_direction_frames, actor->creature.facing);
        dungeon_counters = &g_dungeon_status;
        dungeon_counters->activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *facing_frames;
            void *anim_table;
            anim_table = sprite->frameTable;
            if (anim_table == griffon_frame_set_4) {
                sprite->frameTable = griffon_reset_direction_frames;
            } else if (anim_table == griffon_reset_direction_frames) {
                sprite->frameTable = griffon_sleep_direction_frames;
            }
            facing_frames = sprite->frameTable;
            select_sprite_entry(
                sprite, facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                0);
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, actor->creature.facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = update_griffon_actor_behavior;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            dungeon_status = &g_dungeon_status;
            if (!(dungeon_status->flags & TURN_ACTORS_MOVE)
                && ((actor->creature.hp_delta == 0)
                    || (apply_healing_or_begin_recoil(body, position, sprite, 0) == 0))) {

                if (actor->creature.mp == 0) {
                    if (dungeon_status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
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
                    update_griffon_parent_motion(body, position, sprite, actor);
                    return;
                }
                if (actor->creature.pending_turn_updates == 0) {
                    return;
                }
                if (has_pending_actor_or_turn_action(actor) != 0) {
                    if (move_actor_after_in_turn_order(
                             actor,
                             NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }

                update_actor_status_and_mp(actor);
                on_actor_status_updated(actor);
                if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                    SpriteFrameState *room_base;
                    s32 room_id;
                    room_base = &reference_tile_object;
                    room_id = sprite->room_index;
                    if (((room_id == room_base->room_index)
                         && (room_id >= 0))
                        || (get_tile_chebyshev_distance(room_base, sprite) < 2)) {
                        if (!(generate_random_value() & 7)) {
                            end_actor_status_effects(actor, STATUS_SLEEP);
                        }
                    }
                }
                if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                    return;
                }

                SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, actor->creature.facing);
                if (sprite->flags & SPRITE_OFFSCREEN) {
                    actor->creature.state_flags &= ~ACTOR_ASLEEP;
                    body->action_callback.handler = update_griffon_actor_behavior;
                    return;
                }
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                body->action_phase++;
                return;
            }
        }
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        dungeon_counters_2 = &g_dungeon_status;
        dungeon_counters_2->activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, actor->creature.facing);
        body->action_callback.handler = update_griffon_actor_behavior;
        return;

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_for_griffon_mp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = griffon_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, entity->creature.facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
    {
        u32 entity_flags;

        if (entity->creature.mp != 0) {

            SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, entity->creature.facing);
            entity->creature.state_flags |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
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
            update_griffon_parent_motion(body, position, sprite, entity);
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

        SELECT_VIEW_FRAMES(sprite, griffon_reset_direction_frames, entity->creature.facing);
        entity->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
    }
        break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
            body->action_callback.handler = update_griffon_actor_behavior;
        }

        return;
    }
}

/* Follows the carrier while the actor is lifted, swapping its sleep frames back if it is awake and has MP. Once set
 * down, resumes its behavior if the floor trap check is positive. */
void update_griffon_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, motion, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_griffon_actor_behavior;
    } else if (sprite->frameTable == griffon_sleep_direction_frames && !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, griffon_move_direction_frames, actor->creature.facing);
    }
}

/*
 * Runs update_thrown_actor_travel and installs update_griffon_actor_behavior only when it
 * succeeds and the signed floor-trap check returns positive.
 */
void finish_griffon_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_griffon_actor_behavior when it
 * returns nonzero.
 */
void finish_griffon_terrain_settle(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}

/*
 * Runs update_actor_random_warp and installs update_griffon_actor_behavior when it returns
 * nonzero.
 */
void update_griffon_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, sprite, actor)) {
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}

/* Runs update_actor_fade_in and installs update_griffon_actor_behavior when it returns nonzero. */
void finish_griffon_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, sprite)) {
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}

/* Projects visible sprites in the linked effect chain using the shared depth adjustment. */
s32 project_griffon_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite)
{
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = griffon_sprite_vertex_y_offset[0];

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

/* The action reads signed halfwords from the actor and stores the scratch values as full words. */

void spin_and_grow_sprite(u16 *record_data, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 height;

    sprite->angle_z += 0x320;
    height = sprite->scale_y + 0x200;
    sprite->scale_x = sprite->scale_y = height;
    if (height >= (ONE * 2)) {
        record_data[-1] |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a tinted sprite above the source with randomized rotation and an angle-and-height update
 * callback. */
void create_tinted_rotated_sprite(PositionedSpriteEffectBody *unused_0, ObjectPosition *source_pos, SpriteFrameState *unused_sprite, s8 green, u8 red_blue)
{
    ObjectNodeHeader *node;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    u8 *node_params;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = spin_and_grow_sprite;
        register_node(node, project_sprite_chain);

        sprite = node->sprite;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = node->position;
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        position->z.w.i = source_pos->z.w.i - 0x28;

        sprite = node->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        sprite->depth_bias = 6;
        node_params = NODE_BODY(node);
        node_params[0] = 0x70;
        node_params[1] = 0x10;
        node_params[2] = 0x10;
        sprite->color.c.g = green;
        sprite->color.c.r = red_blue;
        sprite->color.c.b = red_blue;
        sprite->angle_z = rand() & ANGLE_MASK;

        memcpy(NODE_BODY(node) + 0x28, griffon_tinted_sprite_commands, 12);
        sprite->source = NODE_BODY(node) + 0x28;
    }
}

/*
 * Creates a tinted sprite with scale 16 until the final 15 ticks, then increases its scale by six
 * per tick. Decrements the signed 16-bit lifetime and flags removal at zero or below.
 */
void emit_tinted_sprites_and_expire(PositionedSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 ticks_left = effect->ticks_remaining;

    if (ticks_left >= 16) {
        create_tinted_rotated_sprite(effect, position, sprite, 0x70, 16);
    } else {
        create_tinted_rotated_sprite(effect, position, sprite, 0x70,
                      ((15 - ticks_left) * 6 + 16) & 0xFF);
    }

    effect->ticks_remaining--;
    if (effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a black sprite effect at the supplied position with a 45-tick lifetime. */
void create_tinted_sprite_emitter(ActorRecord *unused_actor, ObjectPosition *source_pos, SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *effect_node;
    void *node_storage;
    PositionedSpriteEffectBody *effect;
    SpriteFrameState *sprite;
    ObjectPosition *effect_pos;

    effect_node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect_node != NULL) {
        node_storage = effect_node;
        effect = node_storage + 0x20;
        effect->ticks_remaining = 0x2D;
        effect_node->update_callback = emit_tinted_sprites_and_expire;
        register_node(effect_node, project_sprite_chain);
        effect_pos = effect_node->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i;
        sprite = effect_node->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = 0;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->flags |= SPRITE_HIDDEN;
    }
}

/* Stops movement and waits for dungeon activity to finish, then clears the callback and counts the new
 * action. */
void wait_to_begin_griffon_replacement(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    s32 kind = MONSTER_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    entity_data->action_callback.handler = wait_to_begin_griffon_replacement;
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
void finish_griffon_effect_and_tint(MonsterTintTransition *task, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GameWork *fade_state = &g_game_work;

    if (task->phase == 0) {
        griffon_transition_sprite_source[0] = sprite->source;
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

/* Loads transition effects, fades the view tint, replaces the actor, and restores the new actor's facing. */
void advance_griffon_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        run_cd_image_commands(griffon_image_commands, griffon_image_load_done, 0);
        body->tail.scratch.griffon.unk_B0 = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (griffon_image_load_done[0] == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(griffon_image_commands, griffon_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        griffon_cue_seek_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, griffon_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = griffon_cue_seek_done[0];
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
        ObjectPosition *effect_position;
        s32 position_z;

        node = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = finish_griffon_effect_and_tint;
        register_node(node, project_griffon_sprite_chain);
        body->tail.scratch.griffon.effect = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        effect_position = node->position;
        position_z = position->z.v;
        griffon_sprite_vertex_y_offset[0] = 5;
        effect_position->z.v = position_z;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, dungeon_resource_buffer.image_pack + griffon_cd_effect_resource_offsets[effect_index], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        create_tinted_sprite_emitter(body, position, sprite);
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = body->tail.scratch.griffon.effect;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_timer = 0x10;
            body->action_phase++;
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
            unlink_entity_node(actor);
            node = NODE_HEADER(actor);
            /* Active node dispatch tests the sign bit of this callback word. */
            *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, griffon_transition_sprite_source[0], griffon_sprite_vertex_y_offset[0], &monster_replacement_complete) == 0) {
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
 * Runs resolve_actor_floor_trap_once and installs update_griffon_actor_behavior when it returns
 * positive.
 */
void finish_griffon_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}

/*
 * Runs check_grounded_and_enable_hover and installs update_griffon_actor_behavior when it returns
 * positive.
 */
void finish_griffon_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = update_griffon_actor_behavior;
    }
}
