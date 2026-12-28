#include "shared/direction.h"
#include "engine/graphics/sprite_animation.h"
#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Grineut actor spawning, movement, attacks, and sprite effects. */
#include "dungeon/monster/grineut.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "engine/cd.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/animation.h"
#include "dungeon/level/terrain_surface_height_api.h"

ActorRecord *(*const resource07_slot0_entry0)(s16 kind_flags, s16 byte_24, s16 byte_25, s16 value_0a) = spawn_grineut;
void (*const resource07_slot0_entry1)(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part) = update_grineut_motion_and_facing;

/* Creates Grineut at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_grineut(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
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
        node->update_callback = update_grineut_motion_and_facing;
        actor->creature.species = MONSTER_GRINEUT;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = grineut_direction_frames;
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
                    sprite->frameTable = grineut_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = dispatch_grineut_actions;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}

/* Runs actor callbacks and updates facing, animation, movement, and ground contact. */
void update_grineut_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part)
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
        if (callback == dispatch_grineut_actions) {
            call_self = entity;
            callback(call_self, motion, part, call_self);
            return;
        }
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    call_entity = entity;
    call_motion = motion;
    call_part = part;
    old_state = entity->creature.pending_turn_updates;
    call_self = entity;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_part, call_self) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != 0) {
        update_callback(entity, motion, part, entity);
    }
    grineut_callbacks[entity->action_id](entity, motion, part, entity);

    if (old_state != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, part, entity);
    }

    part_flags = part->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        state_or_direction = VIEW_DIRECTION(entity->creature.facing);
        direction_index = state_or_direction;
        direction_copy = state_or_direction;
        if (entity->sprite_direction != direction_copy) {
            if (part->frameTable != 0) {
                u8 *facing_frames = part->frameTable;
                set_sprite_group_frame(part,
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
        if (!(entity_base->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(part->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(part);
            }
        } else {
            part->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        apply_actor_status_tint(entity_base->creature.state_flags, &part->color);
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
                ground_height = (sample_terrain_surface_height(tile_center(part->tile_x), tile_center(part->tile_y),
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
    part->flags |= SPRITE_UPDATED_THIS_FRAME;

}

/* Selects movement, attacks, and spells from actor status and creates sprite effects during idle
 * animation. */
void dispatch_grineut_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectNodeHeader *created;
    ActorRecord *child;
    SpriteFrameState *sub;
    ObjectNodeHeader *effect_node;
    s32 color;
    SpriteSourceEntry *base;
    void *base_word;
    u16 scratch;
    SVECTOR offset;
    s8 result;
    u16 state;
    u8 *table;
    u8 *high_table; /* The second frame set goes through a local of its own because the original does it so. */

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        begin_monster_path_step_or_hop(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        void *next_state;

        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == grineut_sleep_direction_frames) {
            return;
        }

        next_state = grineut_reset_direction_frames;
        high_table = next_state;
        SELECT_VIEW_FRAMES(sprite, high_table, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == grineut_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, grineut_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            table = grineut_direction_frames;
            if (sprite->frameTable != table) {
                SELECT_VIEW_FRAMES(sprite, table, actor->creature.facing);
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, grineut_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_grineut_parent_motion(body, position, sprite, actor);
            SELECT_VIEW_FRAMES(sprite, grineut_frame_set_3, actor->creature.facing);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }

    result = ((s8)find_active_rect_containing_point(sprite->tile_x, sprite->tile_y));
    sprite->room_index = result;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y) {
            choose_grineut_move(body, position, sprite, actor);
            return;
        }
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(actor,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_grineut_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            state = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = state;
            if (!(state & ACTOR_ACTION_PENDING)) {
                choose_grineut_move(body, position, sprite, actor);
                return;
            }
        }

        state = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (state) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_grineut_attack(body, position, sprite, actor) != 0) {
                return;
            }
            begin_grineut_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            ActorRecord *player;
            s16 coordinate;

            coordinate = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                &scratch);
            player = primary_actor_record;
            actor->creature.facing = coordinate;
            if (player->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, grineut_frame_set_3, dispatch_grineut_actions);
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
            begin_actor_spell_action(body, position, sprite, grineut_frame_set_3, dispatch_grineut_actions);
            return;

        case TURN_ACTION_MOVE:
        default:
            choose_grineut_move(body, position, sprite, actor);
            return;
        }
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 index = result;

        if ((index < 0) || !(dungeon_rooms[index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &scratch);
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

    table = grineut_direction_frames;
    if ((sprite->frameTable != table) &&
        (sprite->frameTable != grineut_frame_set_3)) {
        SELECT_VIEW_FRAMES(sprite, table, actor->creature.facing);
        body->tail.scratch.grineut.animation_timer = 1;
    } else if (sprite->flags & SPRITE_ANIM_DONE) {
        s16 timer = body->tail.scratch.grineut.animation_timer - 1;
        u8 *facing_frames;

        body->tail.scratch.grineut.animation_timer = timer;
        if (timer < 0) {
            body->tail.scratch.grineut.animation_timer = (rand() & 0x1F) + 0x20;
        }
        if (body->tail.scratch.grineut.animation_timer < 2) {
            sprite->frameTable = grineut_direction_frames;
        } else {
            sprite->frameTable = grineut_frame_set_3;
        }
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite,
            facing_frames[
                VIEW_DIRECTION(actor->creature.facing)],
            0);
    }

    if (!get_sprite_attachment_offset(sprite->source, sprite, &offset, 1)) {
        return;
    }
    if (sprite->frameTable != grineut_direction_frames) {
        return;
    }

    created = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    /* The null check reuses the sprite register. */
    sprite = body->action_work.effect_node = created;
    effect_node = created;
    if (sprite == 0) {
        return;
    }
    register_node(effect_node, project_sprite_chain);
    color = COLOR_NEUTRAL;
    effect_node->update_callback = griffon_object_callback;
    effect_node->position->x.w.i =
        position->x.w.i + offset.vx;
    effect_node->position->y.w.i =
        position->y.w.i + offset.vy;
    effect_node->position->z.w.i =
        position->z.w.i + offset.vz;
    sub = effect_node->sprite;
    base = &secondary_sprite;
    child = NODE_BODY(effect_node);
    child->action_phase = 0;
    sub->scale_x = sub->scale_y = ONE * 3 / 4;
    sub->color.word = color;
    sub->frame_entry = base;
    sub->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    base_word = base->source;
    sub->frame_index = 0;
    sub->frame_ticks = 0;
    sub->source = base_word;
}


/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void begin_monster_path_step_or_hop(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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

    if (sprite->frameTable != grineut_move_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, grineut_move_direction_frames, actor->creature.facing);
    }

    x = sprite->tile_x;
    y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, tile_mask);

    direction = get_rounded_facing_and_rounding_flag(x, y, actor->creature.path_x[actor->creature.action_param], actor->creature.path_y[actor->creature.action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(direction, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, tile_mask);
    actor->creature.facing = direction;

    if (move_result == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST)
        && !(sprite->flags & SPRITE_OFFSCREEN)) {
        begin_grineut_tile_hop(body, position, sprite, actor);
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
void choose_grineut_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
            try_grineut_attack(body, position, sprite, actor_data) == 0) {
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

/* Starts the directional movement animation and shifts the position opposite the actor's facing. */
void begin_grineut_tile_hop(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction;
    s16 *direction_x;

    direction = FACING_DIRECTION(actor->creature.facing);
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    SELECT_VIEW_FRAMES(sprite, grineut_hop_start_direction_frames, actor->creature.facing);
    direction_x = dir_step_x;
    position->x.v -= direction_x[direction] << 19;
    position->y.v -= dir_step_y[direction] << 19;
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        SELECT_VIEW_FRAMES(sprite, grineut_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
        return 1;
    }
    return -1;
}


/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, grineut_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 resolve_grineut_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = choose_creature_action_unless_blocked(position, secondary_context, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_move != 0) {
        choose_grineut_move(entity, position, secondary_context, entity);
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
        choose_grineut_move(entity, position, secondary_context, entity);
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
 * Moves Grineut to its tile; on arrival spends MP, advances status timers and, unless a floor trap goes off, resumes
 * its behavior. Fast turns keep it on the ground.
 */
void move_grineut_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = &dispatch_grineut_actions;
        body->height_offset.value = 0;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = 0;
    }
}

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void hop_grineut_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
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
        SELECT_VIEW_FRAMES(sprite, grineut_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->tail.scratch.grineut.timer = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->tail.scratch.grineut.timer;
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
                body->tail.scratch.grineut.timer;

            body->action_data.height =
                (-rsin(body->tail.scratch.grineut.timer * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }

        height_offset = body->height_offset.value;
        arc_offset = body->action_data.height;
        height_offset += arc_offset;
        next_move_ticks = --body->tail.scratch.grineut.timer;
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
            SELECT_VIEW_FRAMES(sprite, grineut_landing_direction_frames, actor->creature.facing);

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
        body->action_callback.handler = dispatch_grineut_actions;
        on_actor_status_updated(actor);
    }
}

/*
 * Runs update_linked_actor_motion and installs dispatch_grineut_actions only when it
 * succeeds and the signed floor-trap check returns positive.
 */
void update_grineut_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_grineut_actions;
    }
}

/* Animates a backward step and forward attack, applies damage, then recenters the actor and spends MP. */
void advance_grineut_attack_step(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_y;
    s32 direction;
    s32 wrap_base;
    s32 x_velocity;
    s32 y_velocity;
    s32 z_velocity;
    s32 speed_component;
    s32 facing;

    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
            return;
        }

        facing = FACING_DIRECTION(actor->creature.facing);
        direction = facing + 4;
        wrap_base = direction;
        if (direction < 0) {
            wrap_base = facing + 11;
        }
        direction -= wrap_base & 0x18;
        motion->velocity_x.v =
            dir_step_x[direction] * 0x60000;
        direction_y = dir_step_y[direction];
        motion->velocity_z.v = 0;
        motion->velocity_y.v = direction_y * 0x60000;
        sprite->frameTable = grineut_frame_set_3;
        select_sprite_entry(sprite,
            (*(grineut_frame_set_3 + VIEW_DIRECTION(actor->creature.facing))),
            0);
        body->action_timer = 0;
        body->action_phase += 1;
        return;

    case ACTOR_STAGED_ATTACK_START:
        x_velocity = motion->velocity_x.v;
        y_velocity = motion->velocity_y.v;
        motion->velocity_x.v = x_velocity - (x_velocity >> 2);
        motion->velocity_y.v = y_velocity - (y_velocity >> 2);
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = grineut_attack_direction_frames;
            select_sprite_entry(sprite,
                (*(grineut_attack_direction_frames + VIEW_DIRECTION(actor->creature.facing))),
                0);
            body->action_timer = 0x14;
            body->action_phase += 1;
            return;
        }
        return;

    case ACTOR_STAGED_ATTACK_STRIKE:
        z_velocity = motion->velocity_z.v;
        body->action_timer--;
        if (body->action_timer < 12) {
            z_velocity += 0x1400;
        } else {
            z_velocity += 0x20000;
        }
        motion->velocity_z.v = z_velocity;
        body->height_offset.value += z_velocity;

        if (body->action_timer == 0x11) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
            direction = FACING_DIRECTION(actor->creature.facing);
            speed_component = dir_step_x[direction] * 0x30000;
            motion->velocity_x.v = speed_component + (speed_component >> 2);
            speed_component = dir_step_y[direction] * 0x30000;
            motion->velocity_y.v = speed_component + (speed_component >> 2);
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

        if ((body->action_timer <= 0) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_phase += 1;
            return;
        }
        return;

    case ACTOR_STAGED_ATTACK_FINISH:
        if ((body->action_timer <= 0) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_grineut_actions;
            g_dungeon_status.active_actor = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates == 0) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            actor_update_node_cursor = NODE_HEADER(actor);
        }
    }
}

/* Starts a targeted spell with a two-row effect, waits for its animation, and restores actor movement. */
void cast_grineut_targeted_spell(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR pos;
    s16 is_special;
    ActorAbility *ability;
    void *node;
    SpriteFrameState *state;
    ActorRecord *active_entity;

    is_special = 0;
    state = (SpriteFrameState *)(body->action_phase);
    switch ((u8)state) {
    case ACTOR_LATE_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            s32 kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind) {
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
            s32 use_existing;
            u8 item_id;


            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            use_existing = is_special;
            if (use_existing) {
                node = primary_actor_record;
                actor->creature.target = node;
                goto copy_existing;
            }

            item_id = ability->id;
            if (spell_definitions[item_id].aim == SPELL_AIM_TARGET) {
                node = actor->creature.target;
                if (node != 0) {
copy_existing:
                    state = NODE_HEADER(node)->sprite;
                    actor->creature.target_tile_x = state->tile_x;
                    actor->creature.target_tile_y = state->tile_y;

                }
            } else {
                s8 x;
                s8 y;

                actor->creature.target = scan_actor_along_heading(
                    actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->creature.facing,
                    SPELL_CAST_SCAN_TILES);
                x = actor->creature.target_tile_x;
                y = actor->creature.target_tile_y;
                x = abs(x);
                y = abs(y);
                actor->creature.target_tile_x = x;
                actor->creature.target_tile_y = y;
            }

            pos.vx = motion->x.w.i;
            pos.vy = motion->y.w.i;
            pos.vz = motion->z.w.i;
            if (create_actor_spell_effect(actor, ability, is_special, &body->action_state_flags)) {
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                play_sound_if_enabled(AUDIO_SPELL_CAST);
                create_two_row_object_group(&pos, (ability->id - 1) % 3);
                body->action_phase++;
                return;
            }
            return;

        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        active_entity = primary_actor_record;
        active_entity->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_grineut_actions;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    case ACTOR_LATE_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
                        /* fall through */

    case ACTOR_LATE_SPELL_WAIT_FRAMES:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, grineut_spell_direction_frames, actor->creature.facing);
        body->tail.scratch.grineut.timer = 0x10;
        body->action_phase++;
        return;

    case ACTOR_LATE_SPELL_FINISH:
        body->tail.scratch.grineut.timer--;
        if (body->tail.scratch.grineut.timer == 0) {
            play_sound_if_enabled(0x610);
        }

        if ((sprite->frame_index == 12 &&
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

        if (sprite->frameTable != grineut_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, grineut_direction_frames, actor->creature.facing);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_grineut_actions;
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

/* Applies a value change and knockback, decelerates the actor, then recenters it and restores movement. */
void update_grineut_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s32 direction;
    s16 timer;
    ObjectNodeHeader *owner_node;

    direction = FACING_DIRECTION(entity->creature.movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_LONG_HIT:
        apply_actor_hp_delta(entity);
        motion->velocity_x.v = dir_step_x[direction] << 18;
        motion->velocity_y.v = dir_step_y[direction] << 18;
        body->action_phase++;

        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, grineut_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_LONG_SETTLE;
            return;
        }

        if (entity->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        body->action_timer = timer;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;

    /* fallthrough */
    case ACTOR_RECOIL_LONG_SLIDE:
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
        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, grineut_defeat_direction_frames);
            return;
        }
        SELECT_VIEW_FRAMES(sprite, grineut_hurt_direction_frames, entity->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_RECOIL_LONG_SLIDE_AGAIN:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, grineut_hurt_direction_frames, entity->creature.facing);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_LONG_SETTLE:
        timer = body->action_timer;
        if (timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - current_x) << 15) / timer;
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
        body->action_callback.handler = dispatch_grineut_actions;

        return;

    default:
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_defeat_removal(body, motion, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void shrink_hopping_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_hop_and_shrink(body, motion, sprite, actor);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void advance_grineut_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    advance_actor_removal(body, motion, sprite, actor);
}

/*
 * Runs update_actor_hop_and_grow and installs dispatch_grineut_actions when it returns
 * nonzero.
 */
void grow_hopping_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_grineut_actions;
    }
}

/* Waits for a status effect to clear, updates actor status and activity counts, then restores movement. */
void update_sleeping_monster_and_get_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status;
    s32 actor_flags;
    DungeonGlobalStatus *dungeon_counters;
    DungeonGlobalStatus *dungeon_counters_2;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, grineut_sleep_direction_frames, actor->creature.facing);
        dungeon_counters = &g_dungeon_status;
        dungeon_counters->activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *facing_frames;
            void *anim_table;
            anim_table = sprite->frameTable;
            if (anim_table == grineut_frame_set_3) {
                sprite->frameTable = grineut_reset_direction_frames;
            } else if (anim_table == grineut_reset_direction_frames) {
                sprite->frameTable = grineut_sleep_direction_frames;
            }
            facing_frames = sprite->frameTable;
            select_sprite_entry(
                sprite, facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                0);
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = dispatch_grineut_actions;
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
                    update_grineut_parent_motion(body, position, sprite, actor);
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

                SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
                if (sprite->flags & SPRITE_OFFSCREEN) {
                    actor->creature.state_flags &= ~ACTOR_ASLEEP;
                    body->action_callback.handler = dispatch_grineut_actions;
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
        SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, actor->creature.facing);
        body->action_callback.handler = dispatch_grineut_actions;
        return;

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_for_grineut_mp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = grineut_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, entity->creature.facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
    {
        u32 entity_flags;

        if (entity->creature.mp != 0) {

            SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, entity->creature.facing);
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
            update_grineut_parent_motion(body, position, sprite, entity);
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

        SELECT_VIEW_FRAMES(sprite, grineut_reset_direction_frames, entity->creature.facing);
        entity->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
    }
        break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
            body->action_callback.handler = dispatch_grineut_actions;
        }

        return;
    }
}

/* Follows the carrier while the actor is lifted, swapping its sleep frames back if it is awake and has MP. Once set
 * down, resumes Grineut actions if the floor trap check is positive. */
void update_grineut_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, motion, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = dispatch_grineut_actions;
    } else if (sprite->frameTable == grineut_sleep_direction_frames && !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, grineut_move_direction_frames, actor->creature.facing);
    }
}

/*
 * Runs update_thrown_actor_travel and installs dispatch_grineut_actions only when it
 * succeeds and the signed floor-trap check returns positive.
 */
void update_thrown_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = dispatch_grineut_actions;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_grineut_actions when it
 * returns nonzero.
 */
void settle_grineut_on_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_grineut_actions;
    }
}

/*
 * Runs update_actor_random_warp and installs dispatch_grineut_actions when it returns
 * nonzero.
 */
void update_grineut_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_grineut_actions;
    }
}

/* Runs update_actor_fade_in and installs dispatch_grineut_actions when it returns nonzero. */
void fade_in_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, sprite)) {
        body->action_callback.handler = dispatch_grineut_actions;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_grineut_actions when it
 * returns positive.
 */
void resolve_grineut_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_grineut_actions;
    }
}

/*
 * Runs check_grounded_and_enable_hover and installs dispatch_grineut_actions when it returns
 * positive.
 */
void finish_grineut_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_grineut_actions;
    }
}
