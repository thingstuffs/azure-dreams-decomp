#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/dungeon_effect_views.h"
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "engine/entity/effect_slots.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu.h"
#include "sdk/libc.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Snowman actor spawning, movement, spell and attack sequences, and particle effects. */
#include "dungeon/monster/snowman.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/tile_object.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/effect.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state_ids.h"
#include "slus.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/disc_layout.h"
#include "shared/direction.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/turn_handler.h"
#include "shared/spell_ids.h"

ActorRecord *(*const snowman_spawn_entry)(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_snowman;
void (*const snowman_update_entry)(ActorRecord *actor, ObjectPosition *motion,
                                   SpriteFrameState *sprite) = update_snowman_motion_and_facing;

/* Draws each point of the chain as one pixel with additive blending. */
s32 draw_snowman_point_chain(PointRecord *point, ObjectPosition *position, struct SpriteFrameState *unused_sprite) {
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GameWork *globals = &g_game_work;
    GpuContext *render_state = globals->draw_buffer;
    PointPacket *first_packet = render_state->packetCursor;
    PointPacket *packet;
    s32 ot_index;

    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = first_packet;
    for (;;) {
        ObjectNodeHeader *next_node;

        scratch->position.vx = position->x.w.i;
        packet = scratch->packet_cursor;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;

        scratch->packet_cursor = packet + 1;
        ot_index = RotTransPers(&scratch->position, &packet->xy,
                                &scratch->depth_cue, &scratch->gte_flag);
        scratch->ot_index = ot_index;

        if ((u32)ot_index < GPU_ORDER_DEPTH_LIMIT) {
            DR_MODE *mode_packet;
            u8 r;
            u8 g;
            u8 b;

            packet->color.word = point->color;
            setlen(packet, GPU_TILE_1_LENGTH);
            r = packet->color.c.r;
            g = packet->color.c.g;
            b = packet->color.c.b;
            packet->color.c.r = r;
            packet->color.c.g = g;
            packet->color.c.b = b;
            packet->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);

            addPrim(&scratch->ordering_table[scratch->ot_index], mode_packet);
        }

        next_node = NODE_HEADER(point)->chain_next;

        if (next_node == NULL)
            break;
        point = NODE_BODY(next_node);
        position = next_node->position;
    }

    globals->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Moves and accelerates the sprite, shrinks and fades it, and removes it near the source position or on
 * timeout. */
void move_and_shrink_fading_effect(SnowmanConvergingSpriteBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    s32 distance_x;
    s32 distance_y;
    s16 reduced_size;
    u16 sprite_size;

    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;
    effect->velocity_x += effect->acceleration_x;
    effect->velocity_y += effect->acceleration_y;
    effect->velocity_z += effect->acceleration_z;

    distance_x = __builtin_abs(effect->target_x - position->x.w.i);
    if (distance_x < 16) {
        distance_y = __builtin_abs(effect->target_y - position->y.w.i);
        if (distance_y < 16) {
            NODE_MARK_REMOVE(effect);
        }
    }

    sprite->color.c.r = effect->base_color.c.r * effect->remaining / effect->duration;
    sprite->color.c.g = effect->base_color.c.g * effect->remaining / effect->duration;
    sprite_size = sprite->scale_x;
    reduced_size = sprite_size - 0xC8;
    sprite_size = reduced_size;
    sprite->color.c.b = effect->base_color.c.b * effect->remaining / effect->duration;
    if (reduced_size < 0) {
        sprite_size = 0;
    }
    sprite->scale_x = sprite_size;
    sprite->scale_y = sprite_size;
    effect->remaining -= 8;
    advance_sprite_animation_and_textures(sprite);
    if (effect->remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a timed sprite offset from its owner with motion that converges toward the source position. */
void create_converging_fading_sprite(
    ObjectNodeHeader *origin, s16 effect_id, s32 color, s16 duration,
    s16 offset_x, s16 offset_y, s16 offset_z) {
    ObjectNodeHeader *node;
    SnowmanConvergingSpriteBody *body;
    SpriteFrameState *sprite;
    u16 sprite_flags;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = move_and_shrink_fading_effect;

        node->position->x.w.i =
            origin->position->x.w.i + offset_x;
        node->position->y.w.i =
            origin->position->y.w.i + offset_y;
        node->position->z.w.i =
            origin->position->z.w.i + offset_z - 20;

        body = NODE_BODY(node);
        body->target_x = origin->position->x.w.i;
        body->target_y = origin->position->y.w.i;
        body->target_z = origin->position->z.w.i;
        body->velocity_x = -(offset_x << 16) / (duration / 8) / 2;
        body->velocity_y = -(offset_y << 16) / (duration / 8) / 2;
        body->velocity_z = -(offset_z << 16) / (duration / 8) / 2;
        body->acceleration_x = -(offset_x << 16) / (duration / 8) / 4;
        body->acceleration_y = -(offset_y << 16) / (duration / 8) / 4;
        body->acceleration_z = -(offset_z << 16) / (duration / 8) / 4;

        body->effect_id = effect_id;
        body->remaining = duration;
        body->duration = duration;
        register_node(node, project_sprite_chain);

        sprite = node->sprite;
        sprite_flags = sprite->flags;
        sprite->tpage_abr = BLEND_ADD;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        body->base_color.word = color;
        body->initial_color = color;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}

/* Creates a Snowman actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_snowman(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_side;
    s32 property_flags;
    s32 state_flags;
    ActorRecord *spawned_actor;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;

    spawned_actor = NULL;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        void *direction_frames;

        spawned_actor = NODE_BODY(object);
        object->update_callback = update_snowman_motion_and_facing;
        spawned_actor->creature.species = MONSTER_SNOWMAN;
        register_node(object, project_sprite_chain);

        position = object->position;
        direction_frames = snowman_direction_frames;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = tile_y;
        actor = spawned_actor;
        sprite->frameTable = direction_frames;
        sprite->tile_x = tile_x;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = spawned_actor->creature.property_flags;
            state_flags = spawned_actor->creature.state_flags;
            property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            property_flags = spawned_actor->creature.property_flags;
            state_flags = spawned_actor->creature.state_flags;
            property_flags |= ACTOR_BASE_PLAYER_SIDE;
            state_flags |= ACTOR_PLAYER_SIDE;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if ((spawn_flags & MONSTER_SPAWN_NON_SIDE_MASK) == 0 &&
                   (spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP) == 0 &&
                   (generate_random_value() & 1) != 0) {
            set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
            sprite->frameTable = snowman_sleep_direction_frames;
        }

        init_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_snowman_turn;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }

    return spawned_actor;
}

/* Runs actor callbacks, cycles its idle hop animation, and updates facing, motion, and ground contact. */
void update_snowman_motion_and_facing(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor_copy;
    ActorActionHandler callback;
    s16 pending_updates;
    u16 sprite_flags;
    s16 floor_height;
    s16 ground_height;
    u8 *facing_frames;

    actor_copy = actor;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = actor->action_callback.handler;
        if (early_callback == update_snowman_turn) {
            early_callback(actor, position, sprite, actor);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    pending_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, position, sprite, actor) != 0) {
        return;
    }

    callback = actor->action_callback.handler;
    if (callback != NULL) {
        callback(actor, position, sprite, actor);
    }
    snowman_callbacks[actor->action_id](actor, position, sprite, actor);

    if (actor->action_id == ACTOR_STATE_NO_OP &&
        !(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
        !(actor->creature.state_flags & ACTOR_PARALYZED)) {
        if (sprite->frameTable != snowman_direction_frames &&
            sprite->frameTable != snowman_hop_start_direction_frames &&
            sprite->frameTable != snowman_idle_hop_direction_frames &&
            sprite->frameTable != snowman_landing_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
            actor->action_count = 0;
            actor->action_work.parts.ticks = 10;
        }

        if (sprite->frameTable == snowman_direction_frames) {
            if (actor->action_count++ >= actor->action_work.parts.ticks) {
                SELECT_VIEW_FRAMES(sprite, snowman_hop_start_direction_frames, actor_copy->creature.facing);
                advance_sprite_animation_and_textures(sprite);
                actor->action_work.parts.ticks = 3;
            }
        }

        if (sprite->frameTable == snowman_hop_start_direction_frames) {
            actor->action_work.parts.ticks--;
            if (actor->action_work.parts.ticks <= 0 &&
                (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                SELECT_VIEW_FRAMES(sprite, snowman_idle_hop_direction_frames, actor_copy->creature.facing);
                advance_sprite_animation_and_textures(sprite);
                actor->action_work.parts.ticks = 6;
                actor->height_offset.value += WORLD_UNITS(-32);
                position->velocity_z.v = 0;
                actor->fall_ticks = 0;
            }
        }

        if (sprite->frameTable == snowman_idle_hop_direction_frames) {
            actor->action_work.parts.ticks--;
            if (actor->action_work.parts.ticks <= 0 &&
                (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                SELECT_VIEW_FRAMES(sprite, snowman_landing_direction_frames, actor_copy->creature.facing);
                advance_sprite_animation_and_textures(sprite);
                actor->action_work.parts.ticks = 3;
            }
        }

        if (sprite->frameTable == snowman_landing_direction_frames &&
            --actor->action_work.parts.ticks <= 0 &&
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor_copy->creature.facing);
            actor->action_count = 0;
            actor->action_work.parts.ticks = 20;
        }
    }

    if (pending_updates != actor_copy->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, position, sprite, actor_copy);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        s16 view_index = VIEW_DIRECTION(actor_copy->creature.facing);
        if (actor->sprite_direction != view_index) {
            facing_frames = sprite->frameTable;
            if (facing_frames != NULL) {
                set_sprite_group_frame(sprite, facing_frames[view_index], sprite->frame_index);
            }
            actor->sprite_direction = view_index;
        }

        if (dir_sprite_flag[view_index] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        if (!(actor_copy->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        apply_actor_status_tint(actor_copy->creature.state_flags, &sprite->color);
    } else if (sprite_flags & SPRITE_ANIM_PAUSED) {
        sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
    } else {
        sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (actor->action_state_flags & ACTION_NO_GRAVITY) {
        actor->fall_ticks = 0;
    } else {
        position->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    }
    actor->height_offset.value += position->velocity_z.v;

    if (!(actor->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                      actor_copy->creature.ground_height - HEIGHT_STEP));
        if (floor_height < TERRAIN_NO_FLOOR) {
            ground_height = actor_copy->creature.ground_height;
            if (actor->height_offset.parts.high + ground_height < floor_height) {
                actor_copy->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= ground_height) {
                    actor->height_offset.value = 0;
                } else {
                    actor->height_offset.parts.high = floor_height - ground_height;
                }
                position->velocity_z.v = 0;
                actor_copy->creature.state_flags |= ACTOR_GROUNDED;
                actor->fall_ticks = 0;
            }

            if (actor_copy->creature.state_flags & ACTOR_REFRESH_GROUND) {
                actor_copy->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height = (sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                              actor_copy->creature.ground_height - HEIGHT_STEP));
                actor->height_offset.parts.high += actor_copy->creature.ground_height - floor_height;
                actor_copy->creature.ground_height = floor_height;
            }
        } else {
            actor_copy->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        actor_copy->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i = actor_copy->creature.ground_height + actor->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}

static __inline__ void carry_out_snowman_action(enum TurnActionCode action,
                                                ActorRecord *body, ObjectPosition *position,
                                                SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_ATTACK:
        if (try_snowman_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            begin_snowman_attack(body, position, sprite, actor);
        }
        return;

    case TURN_ACTION_SPECIAL:
        begin_snowman_break_obstacles(body, position, sprite, actor);
        return;

    case TURN_ACTION_WAIT:
        update_actor_status_and_mp(actor);
        return;

    case TURN_ACTION_COMBINED_1:
    case TURN_ACTION_COMBINED_2:
    case TURN_ACTION_COMBINED_3:
        if (look_at_player_and_get_action(actor, sprite) != ACTOR_STATE_ATTACK) {
            update_actor_status_and_mp(actor);
            return;
        }
        /* Fall through to cast. */
    case TURN_ACTION_ABILITY_1:
    case TURN_ACTION_ABILITY_2:
    case TURN_ACTION_ABILITY_3:
        begin_actor_spell_action(body, position, sprite,
                                 snowman_spell_direction_frames, update_snowman_turn);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_snowman_move(body, position, sprite, actor);
        return;
    }
}

/* Snowman can break obstacles and request a replacement after a level gain. */
void update_snowman_turn(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_snowman_stored_path);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != snowman_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, snowman_inactive_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == snowman_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite,
                                  snowman_inactive_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            begin_timed_idle(body, sprite, actor, snowman_direction_frames);
            body->action_work.parts.ticks = 20;
            body->action_id = ACTOR_STATE_NO_OP;
        }
        restore_ground_motion(body);

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(
                body, position, sprite, snowman_hurt_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_snowman(body, position, sprite, actor);
            set_carried_pose(body, sprite, actor, snowman_direction_frames);
            return;
        }

        if (level_up_and_check_replacement(body, position, sprite, actor)) {
            wait_to_begin_snowman_replacement(body, position, sprite, actor);
        }
    }

    if (update_room_and_check_turn(sprite, actor)) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (!on_player_tile(sprite)) {
            if (!action_pending(actor)) {
                if (defer_turn_choice(actor) ||
                    resolve_snowman_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            }
            if (action_pending(actor)) {
                carry_out_snowman_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                         body, position, sprite, actor);
                return;
            }
        }
        choose_snowman_move(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_snowman_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    s32 next_x;
    s32 next_y;
    s32 step_count;
    s32 tile_mask;
    s16 heading;
    s16 move_result;
    s16 x;
    s32 y;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }

    if (body->action_id != ACTOR_STATE_WALK) {
        body->height_offset.value = 0;
        position->velocity_z.v = 0;
        body->fall_ticks = 0;
    }

    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    if (sprite->frameTable != snowman_move_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, snowman_move_direction_frames, actor->creature.facing);
    }

    x = sprite->tile_x;
    y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, tile_mask);

    heading = get_rounded_facing_and_rounding_flag(
        x,
        y,
        actor->creature.path_x[actor->creature.action_param],
        actor->creature.path_y[actor->creature.action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    next_x = sprite->tile_x;
    next_y = sprite->tile_y;

    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(next_x, next_y, tile_mask);

    actor->creature.facing = heading;
    if (move_result == MOVE_UP) {
        if (!(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_snowman_hop_to_tile(body, position, sprite, actor);
            body->action_callback.handler = NULL;
        } else {
            body->action_id = ACTOR_STATE_WALK;
            body->action_callback.handler = NULL;
        }
    } else {
        body->action_id = ACTOR_STATE_WALK;
        body->action_callback.handler = NULL;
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

void choose_snowman_move(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_snowman_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            update_actor_status_and_mp(actor);
        } else {
            order_attack_if_active(actor);
        }
        return;
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    actor_flags = refresh_player_awareness(body, sprite, actor,
                                           NOTICE_RANGE_TILES, FORGET_RANGE_TILES);

    /* Confusion looks in all directions. Blindness alone only checks ahead. */
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            neighbor = adjacent_actor(actor, sprite);
            if (neighbor != NULL) {
                face_neighbor_and_stop(body, sprite, actor, neighbor);
                return;
            }
            roll_confused_turn(actor);
        } else if (actor_ahead(actor, sprite) != NULL) {
            close_path_choice(actor);
            return;
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!action_pending(actor)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s32 direction = formation_direction(actor);
                u16 formation_x = reference_tile_object.tile_x + dir_step_x[direction];
                u16 formation_y = reference_tile_object.tile_y + dir_step_y[direction];

                if (sprite->tile_x == formation_x && sprite->tile_y == formation_y) {
                    close_path_choice(actor);
                    return;
                }

                if (approach_formation(body, sprite, actor, formation_x, formation_y)) {
                    limit_detour = 1;
                }
            } else {
                choose_route_heading(body, sprite, actor);
            }
        }
    } else if (sprite->room_index >= 0 && has_holy_beam(sprite->room_index)) {
        /* Holy Beam takes priority even with an action pending. */
        choose_route_heading(body, sprite, actor);
    } else if (!action_pending(actor)) {
        /* Check the current facing before turning toward the player. */
        neighbor = actor_ahead(actor, sprite);
        if (neighbor != NULL && (neighbor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            within_drop_limit(neighbor, actor) && side_heights_clear(actor, sprite)) {
            close_path_choice(actor);
            return;
        }

        if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
            face_player(body, sprite, actor);
            if (beside_player(sprite) && within_drop_limit(primary_actor_record, actor) &&
                side_heights_clear(actor, sprite)) {
                close_path_choice(actor);
                return;
            }
        } else {
            choose_route_heading(body, sprite, actor);
        }
    }

    for (turn_or_height = 0; turn_or_height < DIRECTION_COUNT; turn_or_height++) {
        s32 heading = actor->creature.facing;
        s16 trial_angle;

        if (rounded_up(body)) {
            trial_angle = heading - heading_offset(turn_or_height);
        } else {
            trial_angle = heading + heading_offset(turn_or_height);
        }

        if (step_clearance(trial_angle, sprite, actor) > MOVE_BLOCKED) {
            if (turn_or_height >= NEAR_PLAYER_OPTIONS && limit_detour) {
                close_path_choice(actor);
                return;
            }
            queue_step(actor, sprite, trial_angle);
            break;
        }

        /* A deferred actor keeps its path open. */
        if (turn_or_height == 0 && off_player_tile(sprite) &&
            try_defer_path_choice(actor)) {
            return;
        }
    }

    if (turn_or_height >= DIRECTION_COUNT) {
        finish_blocked_path(actor);
    } else if (spend_path_step(body, sprite, actor) == 0) {
        close_path_choice(actor);
    } else {
        turn_or_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                       actor->creature.ground_height - HEIGHT_STEP);
        update_path_height(actor, turn_or_height);
    }
}

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, selects camera-relative snowman step frames, and clears the action phase,
 * height offset, vertical velocity and fall ticks.
 */
void begin_snowman_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    SELECT_VIEW_FRAMES(sprite, snowman_hop_start_direction_frames, actor->creature.facing);
    body->height_offset.value = 0;
    position->velocity_z.v = 0;
    body->fall_ticks = 0;
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *neighbor;
    u16 status_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    close_path_choice(actor);
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!action_pending(actor) && (status_flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = 0;
        body->action_callback.handler = NULL;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}

/* Once it can claim the action slot, puts the monster into the attack state, facing its way, and prepares the
 * strike, spending one turn update. */
void begin_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_snowman_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_snowman_move(entity, position, sprite, entity);
        result = 0;
        return result;
    }
    switch (turn_choice) {
    case TURN_CHOICE_WAIT:
        entity->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(entity);
        result = 0;
        return result;
    case TURN_CHOICE_MOVE:
        choose_snowman_move(entity, position, sprite, entity);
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
 * On arrival spends MP and advances status timers; unless a floor trap goes off, resumes Snowman behavior and
 * clears the height offset.
 */
void walk_snowman_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SpriteFrameState *sprite_alias = sprite;

    if (update_actor_movement_to_tile(body, position, sprite_alias, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite_alias, actor) > 0) {
            body->action_callback.handler = update_snowman_turn;
            body->height_offset.value = 0;
        }
    }
}

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void update_snowman_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 actor_flags;
    u16 facing_flags;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, snowman_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value -= body->action_data.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            pos_x = position->x.w.i;
            target_x <<= TILE_SHIFT;
            pos_x -= TILE_SIZE / 2;

            position->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = position->y.w.i;
            pos_y -= TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - pos_y) << 16) /
                body->action_count;

            body->action_data.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }

        height = body->height_offset.value;
        arc_offset = body->action_data.height;
        height += arc_offset;
        next_move_ticks = --body->action_count;
        body->height_offset.value = height;
        if (next_move_ticks < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }

    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, snowman_landing_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
        break;

    case ACTOR_HOP_RECOVER:
        if (sprite->frameTable == snowman_direction_frames) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
        break;
    }
    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
    advance_status_timers(actor);

    dungeon_status = &g_dungeon_status;
    if (dungeon_status->activity_counts.parts.pending_movement_count != 0) {
        dungeon_status->activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->creature.state_flags;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (action_pending(actor)) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->creature.facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x,
                sprite->tile_y,
                reference_tile_object.tile_x,
                reference_tile_object.tile_y,
                &facing_flags);
        }
    }
    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_snowman_turn;
        on_actor_status_updated(actor);
    }
}

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) &&
        (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_snowman_turn;
    }
}

/* Times an attack animation and sound, applies damage, spends MP, and restores actor movement. */
void update_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        return;
    case ACTOR_STAGED_ATTACK_START:
        body->action_timer++;
        if ((body->action_timer == 4) || (sprite->flags & SPRITE_OFFSCREEN)) {
            u8 *direction_table = snowman_attack_frames;

            SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;
    case ACTOR_STAGED_ATTACK_STRIKE:
        body->action_timer++;
        if ((body->action_timer == 7) || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer == 5) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
            return;
        }
        return;
    case ACTOR_STAGED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_snowman_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    }
}

enum {
    SNOWMAN_SPELL_HOLD_TICKS = 20,
    SNOWMAN_SPELL_RELEASE_TICKS = 24,
    SNOWMAN_SPELL_PARTICLES_PER_TICK = 5,
    SNOWMAN_SPELL_PAUSE_COUNT = 4,
    SNOWMAN_SPELL_RESUME_TICKS = 5
};

/* Snowman normally pauses on the third buildup tick and resumes with five ticks left.
 * A loop, animation end or offscreen update can skip ahead to the release pause. */
void update_snowman_spell_cast(ActorRecord *body, ObjectPosition *position,
                               SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            body->action_timer = SNOWMAN_SPELL_RELEASE_TICKS;
            body->action_count = SNOWMAN_SPELL_PAUSE_COUNT;
            body->action_phase++;
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_snowman_turn);
        return;
    }

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_with_sound_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_HELD_SPELL_RELEASE: {
        s16 particle;

        for (particle = 0; particle < SNOWMAN_SPELL_PARTICLES_PER_TICK; particle++) {
            s16 duration = roll_spell_particle_duration();

            create_converging_fading_sprite(
                NODE_HEADER(body), 0, COLOR_NEUTRAL, duration,
                (rand() & 0x7F) - 0x40, (rand() & 0x7F) - 0x40, (rand() & 0x7F) - 0x40);
        }
        if (--body->action_count == 1) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == SNOWMAN_SPELL_RESUME_TICKS) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (--body->action_timer > 0 && !spell_pose_ended(sprite)) {
            return;
        }
        release_spell_and_advance(body);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_timer = SNOWMAN_SPELL_HOLD_TICKS;
        return;
    }

    case ACTOR_HELD_SPELL_FINISH:
        advance_spell_recovery(body, sprite);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        if (sprite->frameTable != snowman_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_always_spending(body, actor, update_snowman_turn);
        return;
    }
}
const SnowmanDirectionTable snowman_attack_direction_offsets = {{
    { 1, 0 },
    { 1, 1 },
    { 0, 1 },
    { -1, 1 },
    { -1, 0 },
    { -1, 65535 },
    { 0, 65535 },
    { 1, 65535 }
}};
const SnowmanDirectionTable oscillating_effect_directions = {{
    { 16, 0 },
    { 13, 13 },
    { 0, 16 },
    { -13, 13 },
    { -16, 0 },
    { -13, 65523 },
    { 0, 65520 },
    { 13, 65523 }
}};

/* Snowman takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_monster_knock_back_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                      ActorRecord *actor) {
    s16 return_frames;
    s32 target_x;
    s32 origin_x;
    s32 origin_y;
    s16 previous_frames;
    ObjectNodeHeader *owner_node;

    switch (body->action_phase) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_actor_hp_delta(actor);
        body->action_timer = 4;
        body->action_phase++;
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, snowman_defeat_direction_frames);
            return;
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase = ACTOR_RECOIL_RETURN_SETTLE;
        return;

    case ACTOR_RECOIL_RETURN_KNOCK_BACK: {
        s16 frames_left;

        frames_left = --body->action_timer;
        if (frames_left > 0) {
            position->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 19;
            position->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 19;
            return;
        }
        if (frames_left != 0) {
            return;
        }
        position->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
        position->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
        body->action_timer = 6;
        body->action_phase++;
        return;
    }

    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, snowman_defeat_direction_frames);
            return;
        }

        return_frames = body->action_timer;
        if (return_frames != 0) {
            target_x = tile_origin(sprite->tile_x);
            origin_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - origin_x) << 16) / return_frames;
            origin_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - origin_y) << 16) /
                body->action_timer;
        }
        previous_frames = body->action_timer--;
        if (previous_frames > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_SETTLE:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable == snowman_hurt_direction_frames) {
            u8 *direction_table;

            direction_table = snowman_direction_frames;
            SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        }

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_snowman_turn;
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    update_actor_defeat_removal(body, position, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_snowman_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
}

void update_snowman_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

/* Runs update_actor_hop_and_grow and installs update_snowman_turn when it returns nonzero. */
void update_snowman_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = update_snowman_turn;
    }
}

/* Runs Snowman while it sleeps: takes its turns, may wake it when the player is in its room or close by, and resumes
 * its behavior once awake. */
void update_sleeping_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    ActorRecord *actor_to_check;
    DungeonGlobalStatus *status;
    s32 actor_flags;
    DungeonGlobalStatus *counter_base;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, snowman_sleep_direction_frames, actor->creature.facing);

        counter_base = &g_dungeon_status;
        counter_base->activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            status = &g_dungeon_status;
            if (status->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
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
                update_carried_snowman(body, position, sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                s8 room_index = sprite->room_index;
                SpriteFrameState *origin = &reference_tile_object;
                s32 tile_distance;

                if ((room_index != origin->room_index) || (room_index < 0)) {
                    tile_distance = get_tile_chebyshev_distance(origin, sprite);
                    actor_to_check = actor;
                    if (tile_distance < WAKE_RANGE_TILES) {
                        if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                            end_actor_status_effects(actor, STATUS_SLEEP);
                        }
                        actor_to_check = actor;
                    }
                } else {
                    if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                    actor_to_check = actor;
                }
            } else {
                actor_to_check = actor;
            }
            if (get_entity_effect_value(&actor_to_check->creature, STATUS_SLEEP) != 0) {
                return;
            }

            SELECT_VIEW_FRAMES(sprite, snowman_wake_direction_frames, actor->creature.facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_callback.handler = update_snowman_turn;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;

            body->action_phase++;
            return;
        }
        SELECT_VIEW_FRAMES(sprite, snowman_wake_direction_frames, actor->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_callback.handler = update_snowman_turn;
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

        body->action_callback.handler = update_snowman_turn;

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_snowman_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s32 entity_flags;
    s32 direction;
    DungeonGlobalStatus *dungeon_status;
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = snowman_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, snowman_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            DungeonGlobalStatus *activity_status;

            sprite->frameTable = snowman_wake_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, snowman_wake_direction_frames[direction & DIRECTION_MASK], 0);
            activity_status = &g_dungeon_status;
            activity_status->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            dungeon_status = &g_dungeon_status;
            if (dungeon_status->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                    return;
                }
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            entity_flags = actor->creature.state_flags;
            if (entity_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }
            if (entity_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                update_carried_snowman(body, position, sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
                update_actor_status_and_mp(actor);
            } else {
                update_actor_status_and_mp(actor);
            }
            on_actor_status_updated(actor);
            if (actor->creature.mp == 0) {
                return;
            }
            sprite->frameTable = snowman_wake_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, snowman_wake_direction_frames[direction & DIRECTION_MASK], 0);
            dungeon_status->activity_counts.parts.pending_action_count++;
        }
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_snowman_turn;

        return;
    default:
        return;
    }
}

/*
 * Follows the carrier while the actor is lifted, swapping the alternate frames back if it is awake and has MP. Once
 * set down, resumes Snowman behaviour if the floor trap check is positive.
 */
void update_carried_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_snowman_turn;
    } else if (sprite->frameTable == snowman_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, snowman_move_direction_frames, actor->creature.facing);
    }
}

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_thrown_actor_travel(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_snowman_turn;
        }
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_snowman_turn when it returns
 * nonzero.
 */
void settle_snowman_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = update_snowman_turn;
    }
}

/* Runs update_actor_random_warp and installs update_snowman_turn when it returns nonzero. */
void update_snowman_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = update_snowman_turn;
    }
}

/* Runs update_actor_fade_in and installs update_snowman_turn when it returns nonzero. */
void update_snowman_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite)) {
        body->action_callback.handler = update_snowman_turn;
    }
}

/* Strikes at the tile near the given height: walls and rocks there are destroyed in a particle burst, for any other
 * actor the attack is resolved. */
void resolve_snowman_attack_at_tile(ActorRecord *actor, s32 target_x, s32 target_y, s32 target_height) {
    s32 sound;
    SnowmanDirectionTable offsets = snowman_attack_direction_offsets;
    ActorRecord *head = actor;
    ActorRecord *owner = head;
    s32 match_x = target_x;
    s32 match_y;
    SpriteFrameState *owner_sprite = NODE_HEADER(head)->sprite;
    ObjectNodeHeader *next_link = head->creature.next_actor_header;
    ObjectPosition *position = NODE_HEADER(head)->position;
    s16 height_arg = target_height;
    s32 center_height;
    s32 low_height;

    actor = NODE_BODY(next_link);
    match_y = target_y;

    if (actor != head) {
        center_height = height_arg;
        low_height = center_height - ATTACK_HEIGHT_REACH;
        do {
            SpriteFrameState *node_sprite = NODE_HEADER(actor)->sprite;
            ObjectPosition *node_position = NODE_HEADER(actor)->position;
            s32 height;

            if ((node_sprite->tile_x == (match_x & 0xFFFF)) &&
                (node_sprite->tile_y == (match_y & 0xFFFF))) {
                height = node_position->z.w.i;
                if (((center_height + ATTACK_HEIGHT_REACH) >= height) && (low_height < height)) {
                    ActorRecord *current = actor;
                    if (current->creature.species >= MONSTER_WALL_OF_FIRE &&
                        current->creature.species <= MONSTER_ROCK) {
                        s16 angle;
                        SignedPair16 *offset;

                        current->creature.hp = 0;
                        current->creature.hp_delta = -1;
                        start_camera_shake(6, 0xC);
                        sound = AUDIO_IMPACT_1;
                        if (current->creature.species == MONSTER_WALL_OF_ICE) {
                            sound = AUDIO_ICE_BREAK;
                        }
                        play_sound_if_enabled(sound);

                        angle = owner->creature.facing;
                        offset = &offsets.entries[FACING_DIRECTION(angle)];
                        spawn_radial_particle_burst(position->x.w.i + (offset->x * 32),
                                                    position->y.w.i + ((offset->y << 16) >> 11), position->z.w.i - 32,
                                                    owner->creature.property_flags, angle);
                    } else {
                        resolve_attack_damage_and_effects(owner, owner_sprite, owner->creature.facing,
                                                          ATTACK_ADJACENT_TILE);
                    }
                }
            }
            actor = NODE_BODY(actor->creature.next_actor_header);
        } while (actor != head);
    }
}

/* For each other actor on the tile near the height, walls and rocks excepted, prepares the attacker's blow with a
 * bonus of 3/2 of its attack. */
void prepare_directional_attacks_for_neighbor_entities(ActorRecord *cursor, s32 tile_x, s32 tile_y, s16 target_height) {
    s32 match_x = tile_x;
    s32 match_y = tile_y;
    ActorRecord *head = cursor;
    ActorRecord *actor = head;
    SpriteFrameState *actor_sprite;

    actor_sprite = NODE_HEADER(head)->sprite;
    cursor = NODE_BODY(actor->creature.next_actor_header);
    while (cursor != head) {
        SpriteFrameState *tile = NODE_HEADER(cursor)->sprite;
        ObjectPosition *height_data = NODE_HEADER(cursor)->position;
        s16 height;

        if ((tile->tile_x == (match_x & 0xFFFF)) &&
            (tile->tile_y == (match_y & 0xFFFF)) &&
            (height = height_data->z.w.i, height <= target_height + 56) &&
            (height > target_height - 56) &&
            (cursor->creature.species < MONSTER_WALL_OF_FIRE || cursor->creature.species > MONSTER_ROCK)) {
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus =
                (actor->creature.current_attack * 3) >> 1;
            prepare_directional_attack(actor, actor_sprite,
                                       actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        }
        cursor = NODE_BODY(cursor->creature.next_actor_header);
    }
}

/* Starts Snowman's strike at the tile ahead, which also breaks walls and rocks. */
void begin_snowman_break_obstacles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = SNOWMAN_STATE_BREAK_OBSTACLES;
            body->action_callback.handler = NULL;
            body->action_phase = ACTOR_BREAK_OBSTACLES_BEGIN;
            SELECT_VIEW_FRAMES(sprite, snowman_break_obstacles_direction_frames, actor->creature.facing);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
        }
    }
}

/* Snowman strikes the tile ahead: actors there are attacked, walls and rocks break. Then it spends MP at a base cost
 * of 4. */
void update_snowman_break_obstacles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    SnowmanDirectionTable direction_offsets = snowman_attack_direction_offsets;
    s32 target_y_or_x_offset;

    switch (body->action_phase) {
    case ACTOR_BREAK_OBSTACLES_BEGIN:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_timer = 20;
        body->action_phase++;
        break;

    case ACTOR_BREAK_OBSTACLES_STRIKE:
        if (((--body->action_timer) == 17) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SignedPair16 *direction_offset;
            s32 height;
            s32 target_x;
            s32 tile_x;
            s32 y_offset;

            sprite->flags |= SPRITE_ANIM_PAUSED;
            height = position->z.w.i;
            tile_x = sprite->tile_x;
            direction_offset = &direction_offsets.entries[FACING_DIRECTION(actor->creature.facing)];
            target_x = tile_x + direction_offset->x;
            y_offset = direction_offset->y;
            target_y_or_x_offset = sprite->tile_y + y_offset;
            target_x &= 0xFFFF;
            prepare_directional_attacks_for_neighbor_entities(actor, target_x, target_y_or_x_offset & 0xFFFF, height);
        }
        if ((body->action_timer == 10) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SWING_FIST);
        }
        if ((body->action_timer == 9) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SignedPair16 *direction_offset;
            u16 angle;
            s32 height;
            s32 tile_x;
            s32 target_x;
            s32 y_offset;

            angle = actor->creature.facing;
            direction_offset = direction_offsets.entries + FACING_DIRECTION(angle);
            height = position->z.w.i;
            tile_x = sprite->tile_x;
            target_y_or_x_offset = direction_offset->x;
            target_x = tile_x + target_y_or_x_offset;
            y_offset = direction_offset->y;
            target_y_or_x_offset = sprite->tile_y + y_offset;
            resolve_snowman_attack_at_tile(actor, target_x & 0xFFFF, target_y_or_x_offset & 0xFFFF, height);
        }
        if ((body->action_timer <= 0) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 0;
            body->action_phase++;
        }
        break;

    case ACTOR_BREAK_OBSTACLES_PLAY_OUT:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position,
                                           sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != snowman_direction_frames) {
                u8 *facing_frames;

                sprite->frameTable = snowman_direction_frames;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                facing_frames = sprite->frameTable;
                select_sprite_entry(sprite,
                                    facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                                    0);
                body->action_phase++;
            }
        }
        break;

    case ACTOR_BREAK_OBSTACLES_FINISH:
        spend_actor_mp(actor, MP_POINTS(4));
        body->action_callback.handler = update_snowman_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;
    }
}

/* Draws the visible sprites of the linked chain, all with the same vertical vertex offset. */
s32 project_snowman_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position,
                                 SpriteFrameState *sprite) {
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = snowman_sprite_vertex_y_offset;

        if (!(sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(payload, position, sprite, sprite->depth_bias);
        }

        next_node = NODE_HEADER(payload)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        payload = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/* Moves the effect along an oscillating path, changes its brightness, and expires it at frame 26. */
void update_effect_motion_and_brightness(RandomizedOscillatingEffectBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    s16 normalized_phase;
    s32 phase_cosine;
    s32 swing_radius;
    s32 radius_cosine;
    s32 sine_angle;
    s32 height_step;
    s32 radius_sine;
    s32 heading_y;
    SignedPair16 *direction_entry;
    s32 heading_x;
    s32 radius;
    s32 x_step;
    s32 x_product;
    s32 y_step;
    s32 y_product;
    SignedPair16 direction;
    SnowmanDirectionTable directions;
    s32 swing_step;
    s32 phase_angle;
    s32 phase_or_sine;
    u8 brightness;
    u32 frame;

    directions = oscillating_effect_directions;

    frame = effect->age;
    switch (frame) {
    case 0:
    case 1:
    case 2:
    case 3:
        brightness = sprite->color.c.b + 0x18;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;

    /* fallthrough */
    case 4:
        effect->swing_radius = 32;
        sprite->angle_z = 0xA00;
        break;

    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 16:
    case 15:
        effect->swing_radius = 24;
        sprite->angle_z += 0x180;
        break;

    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        brightness = sprite->color.c.b - 0xE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        effect->swing_radius = 24;
        sprite->angle_z += 0x30;
        break;

    case 26:
        (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    effect->age++;

    if (sprite->angle_z >= ANGLE_FULL_TURN) {
        sprite->angle_z -= ANGLE_FULL_TURN;
    }

    phase_angle = sprite->angle_z;
    phase_or_sine = phase_angle - ANGLE_QUARTER_TURN;
    phase_angle = phase_or_sine;
    if ((s16)phase_or_sine < 0) {
        phase_angle = phase_or_sine + ANGLE_FULL_TURN;
    }
    normalized_phase = phase_angle;
    phase_cosine = rcos(normalized_phase);
    swing_radius = effect->swing_radius;
    radius_cosine = swing_radius * phase_cosine;
    sine_angle = normalized_phase;

    swing_step = radius_cosine << 4;
    phase_or_sine = rsin(sine_angle);

    direction_entry = directions.entries;
    heading_x = effect->heading;
    radius = effect->swing_radius;

    direction.x = directions.entries[((heading_x - ANGLE_QUARTER_TURN) >> DIRECTION_SHIFT) & DIRECTION_MASK].x;

    radius_sine = radius * phase_or_sine;
    heading_y = effect->heading;

    direction_entry += ((heading_y - ANGLE_QUARTER_TURN) >> DIRECTION_SHIFT) & DIRECTION_MASK;
    direction.y = direction_entry->y;

    height_step = radius_sine << 4;

    position->z.v += height_step;
    x_step = direction.x;
    x_product = x_step * swing_step;

    x_step = x_product >> 4;
    position->velocity_x.v = x_step;
    y_step = direction.y;
    y_product = y_step * swing_step;

    position->velocity_y.v = y_product >> 4;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
}

/* Spawns a small gray oscillating sprite near the source, oriented relative to the camera. */
void spawn_randomized_oscillating_effect(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *sprite,
                                         ActorRecord *actor) {
    SignedPair16 direction;
    SnowmanDirectionTable directions;
    s16 angle;
    s32 jitter;
    s32 coordinate;
    s32 x_offset;
    SignedPair16 *direction_entry;
    ObjectNodeHeader *object;
    RandomizedOscillatingEffectBody *particle;
    ObjectPosition *transform;
    SpriteFrameState *display;

    directions = oscillating_effect_directions;
    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    particle = NODE_BODY(object);
    if (object != NULL) {
        particle->age = 0;
        for (angle = 0; angle < ANGLE_FULL_TURN; angle += ANGLE_STEP) {
            if (VIEW_DIRECTION(angle) == VIEW_DIRECTION_FRONT) {
                particle->heading = angle;
            }
        }

        object->update_callback = update_effect_motion_and_brightness;
        register_node(object, project_sprite_chain);

        display = object->sprite;
        display->tpage_abr = BLEND_ADD;
        display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        transform = object->position;
        jitter = rand() & 0x1F;
        coordinate = (u16)origin->x.w.i - 0x10;
        coordinate += jitter;
        transform->x.w.i = coordinate;
        jitter = rand() & 0x1F;
        coordinate = (u16)origin->y.w.i - 0x10;
        coordinate += jitter;
        transform->y.w.i = coordinate;
        jitter = (rand() & 0x1F) - 0x70;
        coordinate = (u16)origin->z.w.i;
        coordinate += jitter;
        transform->z.w.i = coordinate;

        direction_entry = directions.entries;
        direction.x =
            directions.entries[((particle->heading - ANGLE_QUARTER_TURN) >> DIRECTION_SHIFT) & DIRECTION_MASK].x;
        direction_entry += ((particle->heading - ANGLE_QUARTER_TURN) >> DIRECTION_SHIFT) & DIRECTION_MASK;
        direction.y = direction_entry->y;
        x_offset = direction.x << 19;
        transform->velocity_x.v = x_offset;
        transform->velocity_y.v = direction.y << 19;
        transform->x.v += x_offset;
        transform->y.v += transform->velocity_y.v;

        display = object->sprite;
        display->scale_x = display->scale_y = ONE / 8;
        display->color.c.r = display->color.c.g = display->color.c.b = 0x20;
        display->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        display->flags |= SPRITE_OWN_CLUT;
        particle->sprite_source = snowman_particle_sprite_source;
        display->source = &particle->sprite_source;
    }
}

/* Puts the monster into the replacement state with no turns left; once the choosing is over and no dungeon activity
 * is pending, clears its handler and counts a pending action. */
void wait_to_begin_snowman_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor) {
    s32 replacement_action = SNOWMAN_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    body->action_callback.handler = wait_to_begin_snowman_replacement;
    body->action_id = replacement_action;
    body->action_phase = ACTOR_REPLACE_DELAY;
    actor->creature.pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = replacement_action;
        body->action_phase = ACTOR_REPLACE_DELAY;
        entity_load_phase = ENTITY_LOAD_BEGIN;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* Advances the transition sprite, then restores the view tint to neutral and removes the effect. */
void restore_snowman_scene_tint(MonsterTintTransition *task, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;

    if (task->phase == MONSTER_TINT_PLAY_OVERLAY) {
        snowman_transition_sprite_source[0] = sprite->source;
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(task));
            task->ticks = 16;
            task->phase++;
            return;
        }
    } else {
        game_work->view.tint.parts.r +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.r) / task->ticks;
        game_work->view.tint.parts.g +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.g) / task->ticks;
        game_work->view.tint.parts.b +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.b) / task->ticks;

        task->ticks--;
        if (task->ticks <= 0) {
            NODE_MARK_REMOVE(task);
        }
    }
}

/* Loads transition effects, fades the view tint, replaces the actor, and restores the new actor's facing. */
void update_snowman_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 cue_seek_done;
    CVECTOR *target_color;
    GameWork *game_work = &g_game_work;
    SpriteFrameState *new_sprite;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    ActorRecord *new_actor;

    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(&snowman_image_commands, snowman_image_load_done, IMAGE_QUEUE_READ);
        body->tail.scratch.snowman.unk_AC = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (snowman_image_load_done[0] == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(&snowman_image_commands, snowman_image_load_done, IMAGE_EXECUTE_STREAM);
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        snowman_cue_seek_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, snowman_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 16;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            cue_seek_done = snowman_cue_seek_done[0];
            body->action_timer = previous_ticks;
            if (cue_seek_done == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[get_actor_element_index(actor)];
        game_work->view.tint.parts.r +=
            (target_color->r - game_work->view.tint.parts.r) / body->action_timer;
        game_work->view.tint.parts.g +=
            (target_color->g - game_work->view.tint.parts.g) / body->action_timer;
        game_work->view.tint.parts.b +=
            (target_color->b - game_work->view.tint.parts.b) / body->action_timer;
        return;
    case ACTOR_REPLACE_CREATE_OVERLAY: {
        s16 effect_index;

        node = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = restore_snowman_scene_tint;
        register_node(node, project_snowman_sprite_chain);
        body->tail.scratch.snowman.tint_effect = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        snowman_sprite_vertex_y_offset = -2;
        node->position->z.v = position->z.v;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % REPLACEMENT_EFFECT_COUNT;
        }
        select_record_entry_and_value(
            effect_sprite, dungeon_resource_buffer.image_pack + snowman_cd_effect_resource_offsets[effect_index], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        if (body->action_timer++ < 30) {
            s16 spawn_index;

            for (spawn_index = 0; spawn_index < 8; spawn_index++) {
                spawn_randomized_oscillating_effect(body, position, sprite, actor);
            }
        }
        node = body->tail.scratch.snowman.tint_effect;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, snowman_transition_sprite_source[0],
                                               snowman_sprite_vertex_y_offset, &monster_replacement_complete) == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        return;
    case ACTOR_REPLACE_LOAD_NEW:
        actor->creature.target = load_and_replace_actor(sprite, actor);
        if (actor->creature.target == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        actor->creature.target->creature.facing = actor->creature.facing;
        new_actor = actor->creature.target;
        new_sprite = NODE_HEADER(new_actor)->sprite;
        direction = VIEW_DIRECTION(new_actor->creature.facing);
        direction_frames = new_sprite->frameTable;
        set_sprite_group_frame(new_sprite, direction_frames[direction], new_sprite->frame_index);
        new_sprite->flags &= ~SPRITE_FLIP_X;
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

/* Runs resolve_actor_floor_trap_once and installs update_snowman_turn when it returns positive. */
void update_snowman_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_snowman_turn;
    }
}

/* Runs check_grounded_and_enable_hover and installs update_snowman_turn when it returns nonzero. */
void propagate_snowman_action_flag(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor)) {
        body->action_callback.handler = update_snowman_turn;
    }
}
