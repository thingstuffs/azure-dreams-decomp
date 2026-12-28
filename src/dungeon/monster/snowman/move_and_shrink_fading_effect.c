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

ActorRecord *(*const resource10_slot0_entry0)(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height) = spawn_snowman;
void (*const resource10_slot0_entry1)(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) = update_actor_callbacks_animation_and_ground;

/* Projects linked effect positions and queues their colored pixel and drawing-mode packets by depth. */
s32 draw_snowman_point_chain(PointRecord *item_data, ObjectPosition *coords, struct SpriteFrameState *unused_sprite)
{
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

        scratch->position.vx = coords->x.w.i;
        packet = scratch->packet_cursor;
        scratch->position.vy = coords->y.w.i;
        scratch->position.vz = coords->z.w.i;

        scratch->packet_cursor = packet + 1;
        ot_index = RotTransPers(&scratch->position, &packet->xy,
                                 &scratch->depth_cue, &scratch->gte_flag);
        scratch->ot_index = ot_index;

        if ((u32)ot_index < GPU_ORDER_DEPTH_LIMIT) {
            DR_MODE *mode_packet;
            u8 r;
            u8 g;
            u8 b;

            packet->color.word = item_data->color;
            setlen(packet, GPU_TILE_1_LENGTH);
            r = packet->color.c.r;
            g = packet->color.c.g;
            b = packet->color.c.b;
            packet->color.c.r = r;
            packet->color.c.g = g;
            packet->color.c.b = b;
            packet->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, 0, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), 0);

            addPrim(&scratch->ordering_table[scratch->ot_index], mode_packet);
        }

        next_node = NODE_HEADER(item_data)->chain_next;

        if (next_node == 0)
            break;
        item_data = NODE_BODY(next_node);
        coords = next_node->position;
    }

    globals->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}


/* Moves and accelerates the sprite, shrinks and fades it, and expires it near the target or on timeout. */
void move_and_shrink_fading_effect(SnowmanConvergingSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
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
    if (distance_x < 0x10) {
        distance_y = __builtin_abs(effect->target_y - position->y.w.i);
        if (distance_y < 0x10) {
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
    ObjectNodeHeader *origin, s16 effect_id, s32 effect_value, s16 duration,
    s16 offset_x, s16 offset_y, s16 offset_z)
{
    ObjectNodeHeader *node;
    SnowmanConvergingSpriteBody *work;
    SpriteFrameState *sprite;
    u16 sprite_flags;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        node->update_callback = move_and_shrink_fading_effect;

        node->position->x.w.i =
            origin->position->x.w.i + offset_x;
        node->position->y.w.i =
            origin->position->y.w.i + offset_y;
        node->position->z.w.i =
            origin->position->z.w.i + offset_z - 0x14;

        work = NODE_BODY(node);
        work->target_x = origin->position->x.w.i;
        work->target_y = origin->position->y.w.i;
        work->target_z = origin->position->z.w.i;
        work->velocity_x = -(offset_x << 16) / (duration / 8) / 2;
        work->velocity_y = -(offset_y << 16) / (duration / 8) / 2;
        work->velocity_z = -(offset_z << 16) / (duration / 8) / 2;
        work->acceleration_x = -(offset_x << 16) / (duration / 8) / 4;
        work->acceleration_y = -(offset_y << 16) / (duration / 8) / 4;
        work->acceleration_z = -(offset_z << 16) / (duration / 8) / 4;

        work->effect_id = effect_id;
        work->remaining = duration;
        work->duration = duration;
        register_node(node, project_sprite_chain);

        sprite = node->sprite;
        sprite_flags = sprite->flags;
        sprite->tpage_abr = BLEND_ADD;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        work->base_color.word = effect_value;
        work->initial_color = effect_value;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}


/* Creates a Snowman actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_snowman(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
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
        object->update_callback = update_actor_callbacks_animation_and_ground;
        result->creature.species = MONSTER_SNOWMAN;
        register_node(object, project_sprite_chain);

        part0 = object->position;
        direction_frames = snowman_direction_frames;
        part0->z.w.i = spawn_height;
        part1 = object->sprite;
        kind = flags & MONSTER_SPAWN_SIDE_MASK;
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
        } else if ((flags & -4) == 0 &&
                   (result->creature.property_flags & ACTOR_RESIST_SLEEP) == 0 &&
                   (generate_random_value() & 1) != 0) {
            set_or_clear_actor_status_slot(result, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
            part1->frameTable = snowman_sleep_direction_frames;
        }

        initialize_actor_sprite_and_animation(object, part0, part1, flags);
        result_copy->action_id = ACTOR_STATE_NONE;
        result_copy->route_room = -1;
        result_copy->action_callback.handler = update_snowman_behavior;
        try_move_actor_to_valid_position(result_copy, part0, part1, result);
    }

    return result;
}

/* Initializes Snowman's sprites and behavior handler before moving it to a valid tile. */

/* Runs actor callbacks, cycles its idle hop animation, and updates facing, motion, and ground contact. */
void update_actor_callbacks_animation_and_ground(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *actor_copy;
    ActorActionHandler callback;
    s16 old_direction;
    s16 timer;
    u16 flags;
    s16 height_delta;
    s16 floor_height;
    s16 actor_height;
    s16 view_index_copy;
    u8 *animation;
    s32 shifted_direction;

    actor_copy = actor;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = actor->action_callback.handler;
        if (early_callback == update_snowman_behavior) {
            early_callback(actor, motion, sprite, actor);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    old_direction = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, motion, sprite, actor) != 0) {
        return;
    }

    callback = actor->action_callback.handler;
    if (callback != 0) {
        callback(actor, motion, sprite, actor);
    }
    snowman_callbacks[actor->action_id](actor, motion, sprite, actor);

    if (actor->action_id != ACTOR_STATE_NO_OP ||
        (sprite->flags & SPRITE_UPDATED_THIS_FRAME) ||
        (actor->creature.state_flags & ACTOR_PARALYZED)) {
        shifted_direction = old_direction << 16;
    } else {
        if (sprite->frameTable != snowman_direction_frames &&
            sprite->frameTable != snowman_frame_set_2 &&
            sprite->frameTable != snowman_frame_set &&
            sprite->frameTable != snowman_landing_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
            actor->action_count = 0;
            actor->action_work.parts.ticks = 10;
        }

        if (sprite->frameTable == snowman_direction_frames) {
            timer = actor->action_count++;
            if (timer >= actor->action_work.parts.ticks) {
                SELECT_VIEW_FRAMES(sprite, snowman_frame_set_2, actor_copy->creature.facing);
                advance_sprite_animation_and_textures(sprite);
                actor->action_work.parts.ticks = 3;
            }
        }

        if (sprite->frameTable == snowman_frame_set_2) {
            actor->action_work.parts.ticks--;
            if (actor->action_work.parts.ticks <= 0 &&
                (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                SELECT_VIEW_FRAMES(sprite, snowman_frame_set, actor_copy->creature.facing);
                advance_sprite_animation_and_textures(sprite);
                actor->action_work.parts.ticks = 6;
                actor->height_offset.value += -0x200000;
                motion->velocity_z.v = 0;
                actor->fall_ticks = 0;
            }
        }

        if (sprite->frameTable == snowman_frame_set) {
            actor->action_work.parts.ticks--;
            if (actor->action_work.parts.ticks <= 0 &&
                (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                SELECT_VIEW_FRAMES(sprite, snowman_landing_direction_frames, actor_copy->creature.facing);
                advance_sprite_animation_and_textures(sprite);
                actor->action_work.parts.ticks = 3;
            }
        }

        if (sprite->frameTable != snowman_landing_direction_frames) {
            shifted_direction = old_direction << 16;
        } else {
            actor->action_work.parts.ticks--;
            if (actor->action_work.parts.ticks > 0) {
                shifted_direction = old_direction << 16;
            } else {
                if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                    SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor_copy->creature.facing);
                    actor->action_count = 0;
                    actor->action_work.parts.ticks = 20;
                }
                shifted_direction = old_direction << 16;
            }
        }
    }

    if ((shifted_direction >> 16) != actor_copy->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, motion, sprite, actor_copy);
    }

    flags = sprite->flags;
    if (!(flags & SPRITE_OFFSCREEN)) {
        s16 view_index;
        s32 saved_direction;

        saved_direction = VIEW_DIRECTION(actor_copy->creature.facing);
        view_index = saved_direction;
        view_index_copy = saved_direction;
        if (actor->sprite_direction != view_index) {
            animation = sprite->frameTable;
            if (animation != 0) {
                set_sprite_group_frame(sprite, animation[view_index], sprite->frame_index);
            }
            actor->sprite_direction = saved_direction;
        }

        if (dir_sprite_flag[view_index_copy] != 0) {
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
    } else if (flags & SPRITE_ANIM_PAUSED) {
        sprite->flags = flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
    } else {
        sprite->flags = flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (actor->action_state_flags & ACTION_NO_GRAVITY) {
        actor->fall_ticks = 0;
    } else {
        motion->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    }
    actor->height_offset.value += motion->velocity_z.v;

    if (!(actor->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = (sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
            actor_copy->creature.ground_height - HEIGHT_STEP));
        if (floor_height < TERRAIN_NO_FLOOR) {
            actor_height = actor_copy->creature.ground_height;
            if (actor->height_offset.parts.high + actor_height < floor_height) {
                actor_copy->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= actor_height) {
                    actor->height_offset.value = 0;
                } else {
                    height_delta = floor_height - actor_copy->creature.ground_height;
                    actor->height_offset.parts.high = height_delta;
                }
                motion->velocity_z.v = 0;
                actor_copy->creature.state_flags |= ACTOR_GROUNDED;
                actor->fall_ticks = 0;
            }

            if (actor_copy->creature.state_flags & ACTOR_REFRESH_GROUND) {
                actor_copy->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height = (sample_terrain_surface_height(tile_center(sprite->tile_x),
                    tile_center(sprite->tile_y), actor_copy->creature.ground_height - HEIGHT_STEP));
                actor->height_offset.parts.high += actor_copy->creature.ground_height - floor_height;
                actor_copy->creature.ground_height = floor_height;
            }
        } else {
            actor_copy->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        actor_copy->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    motion->z.w.i = actor_copy->creature.ground_height + actor->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;

}

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void update_snowman_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 direction_aux;
    s8 tile_record;
    u16 action_state;
    u32 initial_flags = g_dungeon_status.flags;

    if (initial_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_snowman_stored_path(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        u8 *animations;

        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == snowman_sleep_direction_frames) {
            return;
        }
        animations = snowman_inactive_direction_frames;
        SELECT_VIEW_FRAMES(sprite, animations, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == snowman_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, snowman_inactive_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            u8 *animations = snowman_direction_frames;

            if (sprite->frameTable != animations) {
                SELECT_VIEW_FRAMES(sprite, animations, actor->creature.facing);
            }
            body->action_count = 0;
            body->action_work.parts.ticks = 0x14;
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, snowman_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_snowman_parent_motion(body, position, sprite, actor);
            SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
            body->height_offset.value = 0;
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            if (apply_pending_actor_level_up(body, position, sprite, actor) != 0) {
                wait_to_begin_snowman_replacement(body, position, sprite, actor);
            }
        }
    }

    tile_record = find_active_rect_containing_point(sprite->tile_x,
        sprite->tile_y);
    sprite->room_index = tile_record;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y) ) {
            choose_snowman_move(body, position, sprite, actor);
            return;
        }
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(actor,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_snowman_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            action_state = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_state;
            if (!(action_state & ACTOR_ACTION_PENDING)) {
                choose_snowman_move(body, position, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
            if (try_snowman_attack(body, position, sprite, actor) != 0) {
                return;
            }
            begin_snowman_attack(body, position, sprite, actor);
            return;
        case TURN_ACTION_SPECIAL:
            begin_snowman_break_obstacles(body, position, sprite, actor);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            {
                ActorRecord *player;
                s16 direction;

                direction = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &direction_aux);
                player = primary_actor_record;
                actor->creature.facing = direction;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(body, position, sprite, snowman_spell_direction_frames, update_snowman_behavior);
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
            begin_actor_spell_action(body, position, sprite, snowman_spell_direction_frames, update_snowman_behavior);
            return;
        default:
            choose_snowman_move(body, position, sprite, actor);
            return;
        }
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 record_index = tile_record;

        if ((record_index < 0) ||
            !(dungeon_rooms[record_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &direction_aux);
                }
            }
        }
    }
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_snowman_stored_path(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 next_x;
    s32 next_y;
    s32 step_count;
    s32 move_flags;
    s16 heading;
    s16 move_result;
    s16 x;
    s32 y;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }

    if (body->action_id != ACTOR_STATE_WALK) {
        body->height_offset.value = 0;
        motion->velocity_z.v = 0;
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
    move_flags = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        move_flags = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, move_flags);

    heading = get_rounded_facing_and_rounding_flag(
        x,
        y,
        actor->creature.path_x[actor->creature.action_param],
        actor->creature.path_y[actor->creature.action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    move_flags = TILE_OTHER_SIDE_COUNT_MASK;
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    next_x = sprite->tile_x;
    next_y = sprite->tile_y;

    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        move_flags = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(next_x, next_y, move_flags);

    actor->creature.facing = heading;
    if (move_result == MOVE_UP) {
        if (!(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_snowman_hop_to_tile(body, motion, sprite, actor);
            body->action_callback.handler = 0;
        } else {
            body->action_id = ACTOR_STATE_WALK;
            body->action_callback.handler = 0;
        }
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
void choose_snowman_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
            try_snowman_attack(body, position, sprite, actor_data) == 0) {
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
 * Sets ACTOR_STATE_HOP_TO_TILE, selects camera-relative snowman step frames, and clears the action phase,
 * height offset, vertical velocity and fall ticks.
 */
void begin_snowman_hop_to_tile(ActorRecord *actor_state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    actor_state->action_id = ACTOR_STATE_HOP_TO_TILE;
    actor_state->action_phase = 0;
    SELECT_VIEW_FRAMES(sprite, snowman_frame_set_2, actor->creature.facing);
    actor_state->height_offset.value = 0;
    motion->velocity_z.v = 0;
    actor_state->fall_ticks = 0;
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
        return 1;
    }
    return -1;
}


/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 resolve_snowman_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = choose_creature_action_unless_blocked(position, secondary_context, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_move != 0) {
        choose_snowman_move(entity, position, secondary_context, entity);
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
        choose_snowman_move(entity, position, secondary_context, entity);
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
 * On completed movement, spends MP and advances status timers, then resumes Snowman behavior and
 * clears its timer only after a positive signed floor-trap check. /
 */
void move_snowman_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    void *check_value = sprite;

    if (update_actor_movement_to_tile(body, motion, check_value, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(check_value, actor) > 0) {
            body->action_callback.handler = update_snowman_behavior;
            body->height_offset.value = 0;
        }
    }
}

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void hop_snowman_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 actor_flags;
    u16 direction_aux;
    DungeonGlobalStatus *globals;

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
            pos_x = motion->x.w.i;
            target_x <<= TILE_SHIFT;
            pos_x -= TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = motion->y.w.i;
            pos_y -= TILE_SIZE / 2;
            motion->velocity_y.v =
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
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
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

    motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
    advance_status_timers(actor);

    globals = &g_dungeon_status;
    if (globals->activity_counts.parts.pending_movement_count != 0) {
        globals->activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->creature.state_flags;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->creature.facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x,
                sprite->tile_y,
                reference_tile_object.tile_x,
                reference_tile_object.tile_y,
                &direction_aux);
        }
    }
    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_snowman_behavior;
        on_actor_status_updated(actor);
    }
}

/*
 * Runs update_linked_actor_motion and installs update_snowman_behavior only when it succeeds and
 * the signed floor-trap check returns positive.
 */
void update_snowman_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_snowman_behavior;
    }
}

/* Times an attack animation and sound, applies damage, spends MP, and restores actor movement. */
void advance_timed_attack_animation_and_damage(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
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
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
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
            body->action_callback.handler = update_snowman_behavior;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    }
}

/* Starts a targeted spell effect, emits converging particles, and restores actor status after the
 * animation. */
void advance_snowman_spell_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 i;
    ActorAbility *ability;
    SpriteFrameState *target_sprite;
    s16 effect_flags;

    effect_flags = 0;
    switch (body->action_phase) {
                /* fallthrough */
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                effect_flags = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                effect_flags = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                effect_flags = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        } else {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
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
                ability = NULL;
                break;
            }
        }
        if (ability->id != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (effect_flags) {
                actor->creature.target = primary_actor_record;
                target_sprite = NODE_HEADER(actor->creature.target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                if (actor->creature.target != NULL) {
                    target_sprite = NODE_HEADER(actor->creature.target)->sprite;
                    actor->creature.target_tile_x = target_sprite->tile_x;
                    actor->creature.target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->creature.target = scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing, SPELL_CAST_SCAN_TILES);
                actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
            }
            if (create_actor_spell_effect(actor, ability, effect_flags, &body->action_state_flags)) {
                body->action_timer = 0x18;
                body->action_count = 4;
                body->action_phase++;
            }
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_snowman_behavior;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);

    /* fallthrough */
    case ACTOR_HELD_SPELL_RELEASE:
        for (i = 0; i < 5; i++) {
            effect_flags = (rand() & 0xFF) | 0x80;
            create_converging_fading_sprite(NODE_HEADER(body), 0, 0x00808080, effect_flags, (rand() & 0x7F) - 0x40,
                                            (rand() & 0x7F) - 0x40, (rand() & 0x7F) - 0x40);
        }
        body->action_count--;
        if (body->action_count == 1) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 5) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        body->action_timer--;
        if (body->action_timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        body->action_phase++;
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_timer = 0x14;
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (g_dungeon_status.active_actor == NULL) {
            body->action_timer = 0;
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
        if (sprite->frameTable != snowman_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, snowman_direction_frames, actor->creature.facing);
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_snowman_behavior;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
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

/* Applies a value change and directional displacement, then returns the actor to its tile and restores
 * movement. */
void update_monster_knock_back_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 return_frames;
    s32 origin_y;
    s16 previous_frames;
    ObjectNodeHeader *owner_node;

    switch (body->action_phase) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_actor_hp_delta(actor);
        body->action_timer = 4;
        body->action_phase++;
        if (actor->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, snowman_defeat_direction_frames);
            return;
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase = ACTOR_RECOIL_RETURN_SETTLE;
        return;

    case ACTOR_RECOIL_RETURN_KNOCK_BACK:
    {
        s16 frames_left;

        frames_left = --body->action_timer;
        if (frames_left > 0) {
            motion->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 19;
            motion->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 19;
            return;
        }
        if (frames_left != 0) {
            return;
        }
        motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
        motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
        body->action_timer = 6;
        body->action_phase++;
        return;
    }

    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (actor->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, snowman_defeat_direction_frames);
            return;
        }

        return_frames = body->action_timer;
        if (return_frames != 0) {
            motion->velocity_x.v =
                ((tile_origin(sprite->tile_x) - ({ motion->x.w.i - TILE_SIZE / 2; })) << 16) / return_frames;
            origin_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((tile_origin(sprite->tile_y) - origin_y) << 16) /
                body->action_timer;
        }
        previous_frames = body->action_timer--;
        if (previous_frames > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_SETTLE:
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable == snowman_hurt_direction_frames) {
            u8 *direction_table;

            direction_table = snowman_direction_frames;
            SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        }

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_snowman_behavior;
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_defeat_removal(body, motion, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void shrink_hopping_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_hop_and_shrink(body, motion, sprite, actor);
}

void advance_snowman_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    advance_actor_removal(body, motion, sprite, actor);
}

/* Runs update_actor_hop_and_grow and installs update_snowman_behavior when it returns nonzero. */
void grow_hopping_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = update_snowman_behavior;
    }
}

/* Waits for a status effect to clear, updates actor status and activity counts, then restores movement. */
void update_sleeping_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
                update_snowman_parent_motion(body, position, sprite, actor);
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
                s8 coordinate = sprite->room_index;
                SpriteFrameState *origin = &reference_tile_object;
                s32 probe_result;

                if ((coordinate != origin->room_index) || (coordinate < 0)) {
                    probe_result = get_tile_chebyshev_distance(origin, sprite);
                    actor_to_check = actor;
                    if (probe_result < 2) {
                        if (!(generate_random_value() & 7)) {
                            end_actor_status_effects(actor, STATUS_SLEEP);
                        }
                        actor_to_check = actor;
                    }
                } else {
                    if (!(generate_random_value() & 7)) {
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
                body->action_callback.handler = update_snowman_behavior;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;

            body->action_phase++;
            return;
        }
        SELECT_VIEW_FRAMES(sprite, snowman_wake_direction_frames, actor->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_callback.handler = update_snowman_behavior;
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

        body->action_callback.handler = update_snowman_behavior;

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_snowman_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 entity_flags;
    s32 direction;
    DungeonGlobalStatus *shared_state;
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = snowman_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, snowman_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (entity->creature.mp != 0) {
            DungeonGlobalStatus *shared_counter;

            sprite->frameTable = snowman_wake_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, snowman_wake_direction_frames[direction & DIRECTION_MASK], 0);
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
                update_snowman_parent_motion(body, position, sprite, entity);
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
            sprite->frameTable = snowman_wake_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, snowman_wake_direction_frames[direction & DIRECTION_MASK], 0);
            shared_state->activity_counts.parts.pending_action_count++;
        }
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_snowman_behavior;

        return;
    default:
        return;
    }
}

/*
 * Follows the carrier while the actor is lifted, swapping the alternate frames back if it is awake and has MP. Once
 * set down, resumes Snowman behaviour if the floor trap check is positive.
 */
void update_snowman_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, motion, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_snowman_behavior;
    } else if (sprite->frameTable == snowman_sleep_direction_frames && !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, snowman_move_direction_frames, actor->creature.facing);
    }
}

/*
 * Runs update_thrown_actor_travel and installs update_snowman_behavior only when it succeeds and
 * the signed floor-trap check returns positive.
 */
void update_thrown_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_thrown_actor_travel(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_snowman_behavior;
        }
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_snowman_behavior when it returns
 * nonzero.
 */
void settle_snowman_on_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = update_snowman_behavior;
    }
}

/* Runs update_actor_random_warp and installs update_snowman_behavior when it returns nonzero. */
void update_snowman_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, sprite, actor)) {
        body->action_callback.handler = update_snowman_behavior;
    }
}

/* Runs update_actor_fade_in and installs update_snowman_behavior when it returns nonzero. */
void fade_in_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, sprite)) {
        body->action_callback.handler = update_snowman_behavior;
    }
}

/* Strikes at the tile near the given height: walls and rocks there are destroyed in a particle burst, for any other
 * actor the attack is resolved. */
void resolve_snowman_attack_at_tile(ActorRecord *actor, s32 target_x, s32 target_y, s32 target_height)
{
    SnowmanDirectionTable offsets = snowman_attack_direction_offsets;
    ActorRecord *head = actor;
    ActorRecord *owner = head;
    s32 match_x = target_x;
    s32 match_y;
    SpriteFrameState *owner_data = NODE_HEADER(head)->sprite;
    ObjectNodeHeader *next_link = head->creature.next_actor_header;
    ObjectPosition *position = NODE_HEADER(head)->position;
    s16 height_arg = target_height;
    s32 center_height;
    s32 low_height;

    actor = NODE_BODY(next_link);
    match_y = target_y;

    if (actor != head) {
        center_height = height_arg;
        low_height = center_height - 0x40;
        do {
            SpriteFrameState *node_data = NODE_HEADER(actor)->sprite;
            ObjectPosition *node_position = NODE_HEADER(actor)->position;
            s32 height;

            if ((node_data->tile_x == (match_x & 0xFFFF)) &&
                (node_data->tile_y == (match_y & 0xFFFF))) {
                height = node_position->z.w.i;
                if (((center_height + 0x40) >= height) && (low_height < height)) {
                    ActorRecord *current = actor;
                    if (current->creature.species >= MONSTER_WALL_OF_FIRE && current->creature.species <= MONSTER_ROCK) {
                        s16 angle;
                        SignedPair16 *offset;

                        current->creature.hp = 0;
                        current->creature.hp_delta = -1;
                        start_camera_shake(6, 0xC);
                        target_y = 0x601;
                        if (current->creature.species == MONSTER_WALL_OF_ICE) {
                            target_y = 0x80B;
                        }
                        play_sound_if_enabled(target_y);

                        angle = owner->creature.facing;
                        offset = &offsets.entries[FACING_DIRECTION(angle)];
                        spawn_radial_particle_burst(position->x.w.i + (offset->x * 32), position->y.w.i +
                                  ((offset->y << 16) >> 11), position->z.w.i - 0x20, owner->creature.property_flags,
                            angle);
                    } else {
                        resolve_attack_damage_and_effects(owner, owner_data, owner->creature.facing, 1);
                    }
                }
            }
            actor = NODE_BODY(actor->creature.next_actor_header);
        } while (actor != head);
    }

}

/* For each other actor on the tile near the height, walls and rocks excepted, prepares the attacker's blow with a
 * bonus of 3/2 of its attack. */
void prepare_directional_attacks_for_neighbor_entities(ActorRecord *cursor, s32 tile_x, s32 tile_y, s16 target_height)
{
    s32 match_x = tile_x;
    s32 match_y = tile_y;
    ActorRecord *head = cursor;
    ActorRecord *actor = head;
    void *owner;

    owner = NODE_HEADER(head)->sprite;
    cursor = NODE_BODY(actor->creature.next_actor_header);
    while (cursor != head) {
        SpriteFrameState *tile = NODE_HEADER(cursor)->sprite;
        ObjectPosition *height_data = NODE_HEADER(cursor)->position;
        s16 height;

        if ((tile->tile_x == (match_x & 0xFFFF)) &&
            (tile->tile_y == (match_y & 0xFFFF)) &&
            (height = height_data->z.w.i, height <= target_height + 0x38) &&
            (height > target_height - 0x38) &&
            (cursor->creature.species < MONSTER_WALL_OF_FIRE || cursor->creature.species > MONSTER_ROCK)) {
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus =
                (actor->creature.current_attack * 3) >> 1;
            prepare_directional_attack(actor, owner,
                          actor->creature.facing, 1, 0);
        }
        cursor = NODE_BODY(cursor->creature.next_actor_header);
    }
}

/* Starts Snowman's strike at the tile ahead, which also breaks walls and rocks. */
void begin_snowman_break_obstacles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *anim_state, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = SNOWMAN_STATE_BREAK_OBSTACLES;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(anim_state, snowman_break_obstacles_direction_frames, actor->creature.facing);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
        }
    }
}

/* Snowman strikes the tile ahead: actors there are attacked, walls and rocks break. Then it spends MP at a base cost
 * of 4. */
void update_snowman_break_obstacles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    SnowmanDirectionTable direction_offsets = snowman_attack_direction_offsets;
    s32 offset_coord;

    switch (body->action_phase) {
    case ACTOR_BREAK_OBSTACLES_BEGIN:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_timer = 0x14;
        body->action_phase++;
        break;

    case ACTOR_BREAK_OBSTACLES_STRIKE:
        if (((--body->action_timer) == 0x11) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SignedPair16 *direction_offset;
            s32 height;
            s32 target_x;
            s32 tile_x;
            s32 y_offset;

            sprite->flags |= SPRITE_ANIM_PAUSED;
            height = position->z.w.i;
            tile_x = sprite->tile_x;
            direction_offset = &direction_offsets.entries[FACING_DIRECTION(entity->creature.facing)];
            target_x = tile_x + direction_offset->x;
            y_offset = direction_offset->y;
            offset_coord = sprite->tile_y + y_offset;
            target_x &= 0xFFFF;
            prepare_directional_attacks_for_neighbor_entities(entity, target_x, offset_coord & 0xFFFF, height);
        }
        if ((body->action_timer == 0x0A) ||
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

            angle = entity->creature.facing;
            direction_offset = direction_offsets.entries + FACING_DIRECTION(angle);
            height = position->z.w.i;
            tile_x = sprite->tile_x;
            offset_coord = direction_offset->x;
            target_x = tile_x + offset_coord;
            y_offset = direction_offset->y;
            offset_coord = sprite->tile_y + y_offset;
            resolve_snowman_attack_at_tile(entity, target_x & 0xFFFF, offset_coord & 0xFFFF, height);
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
                    facing_frames[VIEW_DIRECTION(entity->creature.facing)],
                    0);
                body->action_phase++;
            }
        }
        break;

    case ACTOR_BREAK_OBSTACLES_FINISH:
        spend_actor_mp(entity, MP_POINTS(4));
        body->action_callback.handler = update_snowman_behavior;
        g_dungeon_status.active_actor = 0;
        entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;
    }
}


/* Projects visible sprites in the linked effect chain using the shared depth adjustment. */
s32 project_snowman_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite)
{
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = snowman_sprite_vertex_y_offset;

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

/* Moves the effect along an oscillating path, changes its brightness, and expires it at frame 26. */
void update_effect_motion_and_brightness(RandomizedOscillatingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s16 normalized_phase;
    s32 sine;
    s32 sine_radius;
    s32 sine_product;
    s32 cosine_angle;
    s32 height_step;
    s32 cosine_product;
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
    s32 render_step;
    s32 phase_angle;
    s32 phase_offset;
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
        effect->swing_radius = 0x20;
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
        effect->swing_radius = 0x18;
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
        effect->swing_radius = 0x18;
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
    phase_offset = phase_angle - ANGLE_QUARTER_TURN;
    phase_angle = phase_offset;
    if ((s16)phase_offset < 0) {
        phase_angle = phase_offset + ANGLE_FULL_TURN;
    }
    normalized_phase = phase_angle;
    sine = rcos(normalized_phase);
    sine_radius = effect->swing_radius;
    sine_product = sine_radius * sine;
    cosine_angle = normalized_phase;

    render_step = sine_product << 4;
    phase_offset = rsin(cosine_angle);

    direction_entry = directions.entries;
    heading_x = effect->heading;
    radius = effect->swing_radius;

    direction.x = directions.entries[((heading_x - ANGLE_QUARTER_TURN) >> DIRECTION_SHIFT) & DIRECTION_MASK].x;

    cosine_product = radius * phase_offset;
    heading_y = effect->heading;

    direction_entry += ((heading_y - ANGLE_QUARTER_TURN) >> DIRECTION_SHIFT) & DIRECTION_MASK;
    direction.y = direction_entry->y;

    height_step = cosine_product << 4;

    motion->z.v += height_step;
    x_step = direction.x;
    x_product = x_step * render_step;

    x_step = x_product >> 4;
    motion->velocity_x.v = x_step;
    y_step = direction.y;
    y_product = y_step * render_step;

    motion->velocity_y.v = y_product >> 4;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

}

/* Spawns a small gray oscillating sprite near the source, oriented relative to the camera. */
void spawn_randomized_oscillating_effect(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *sprite, ActorRecord *actor)
{
    SignedPair16 direction;
    SnowmanDirectionTable directions;
    s16 angle;
    s32 jitter;
    s32 coordinate;
    s32 x_offset;
    SignedPair16 *direction_entry;
    ObjectNodeHeader *object;
    RandomizedOscillatingEffectBody *state;
    ObjectPosition *transform;
    SpriteFrameState *display;

    directions = oscillating_effect_directions;
    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    state = NODE_BODY(object);
    if (object != 0) {
        state->age = 0;
        for (angle = 0; angle < ANGLE_FULL_TURN; angle += ANGLE_STEP) {
            if (VIEW_DIRECTION(angle) == VIEW_DIRECTION_FRONT) {
                state->heading = angle;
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
        direction.x = directions.entries[((state->heading - ANGLE_QUARTER_TURN) >> DIRECTION_SHIFT) & DIRECTION_MASK].x;
        direction_entry += ((state->heading - ANGLE_QUARTER_TURN) >> DIRECTION_SHIFT) & DIRECTION_MASK;
        direction.y = direction_entry->y;
        x_offset = direction.x << 19;
        transform->velocity_x.v = x_offset;
        transform->velocity_y.v = direction.y << 19;
        transform->x.v += x_offset;
        transform->y.v += transform->velocity_y.v;

        display = object->sprite;
        display->scale_x = display->scale_y = ONE / 8;
        display->color.c.r = display->color.c.g = display->color.c.b = 0x20;
        display->clut = CLUT_ID(240, 503);
        display->flags |= SPRITE_OWN_CLUT;
        state->sprite_source = snowman_particle_sprite_source;
        display->source = &state->sprite_source;
    }
}

/* Stops movement and waits for dungeon activity to finish, then clears the callback and counts the new
 * action. */
void wait_to_begin_snowman_replacement(ActorRecord *entity_data, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 kind = SNOWMAN_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    entity_data->action_callback.handler = wait_to_begin_snowman_replacement;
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
void restore_snowman_scene_tint(MonsterTintTransition *task, ObjectPosition *position, SpriteFrameState *sprite)
{
    GameWork *fade_state = &g_game_work;

    if (task->phase == 0) {
        snowman_transition_sprite_source[0] = sprite->source;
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
void update_snowman_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
    ActorRecord *actor) {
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
        run_cd_image_commands(snowman_image_commands, snowman_image_load_done, 0);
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

        run_cd_image_commands(snowman_image_commands, snowman_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        snowman_cue_seek_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, snowman_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = snowman_cue_seek_done[0];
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
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, dungeon_resource_buffer.image_pack
            + snowman_cd_effect_resource_offsets[effect_index], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        if (body->action_timer++ < 30) {
            s16 update_count;

            for (update_count = 0; update_count < 8; update_count++) {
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
        if (create_status_linked_render_effect(position, snowman_transition_sprite_source[0], snowman_sprite_vertex_y_offset, &monster_replacement_complete) == 0) {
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

/* Runs resolve_actor_floor_trap_once and installs update_snowman_behavior when it returns positive. */
void resolve_snowman_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = update_snowman_behavior;
    }
}

/* Runs check_grounded_and_enable_hover and installs update_snowman_behavior when it returns nonzero. */
void propagate_snowman_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, motion, sprite, actor)) {
        body->action_callback.handler = update_snowman_behavior;
    }
}
