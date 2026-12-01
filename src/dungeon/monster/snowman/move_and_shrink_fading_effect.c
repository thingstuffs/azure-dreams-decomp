#include "slus/stream_cue.h"
#include "engine/entity/effect_slots.h"
#include "engine/graphics/sprite_scratch.h"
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

void * (*const resource10_slot0_entry0)(s16 flags, s16 kind_id, s16 variant, s32 spawn_value) = spawn_snowman;
void (*const resource10_slot0_entry1)(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) = update_actor_callbacks_animation_and_ground;

/* Projects linked effect positions and queues their colored pixel and drawing-mode packets by depth. */
s32 draw_snowman_point_chain(u8 *item_data, u16 *coords)
{
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    void **globals = ((void * *)(&g_game_work));
    GpuContext *render_state = globals[0];
    TILE_1 *first_packet = render_state->packetCursor;
    TILE_1 *packet;
    s32 ot_index;
    u32 address_mask = 0x00FFFFFF;
    u32 length_mask = 0xFF000000;

    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = first_packet;
    for (;;) {
        scratch->position.vx = coords[1];
        packet = scratch->packet_cursor;
        scratch->position.vy = coords[3];
        scratch->position.vz = coords[5];

        scratch->packet_cursor = packet + 1;
        ot_index = RotTransPers(&scratch->position, (s32 *)&packet->x0,
                                 &scratch->depth_cue, &scratch->gte_flag);
        scratch->ot_index = ot_index;

        if ((u32)ot_index < 480U) {
            u16 tpage;
            DR_MODE *mode_packet;
            u8 r;
            u8 g;
            u8 b;

            /* BYTES: The tile color and command are loaded and stored together. Copying the individual members uses four byte loads and stores. */
            *(u32 *)&packet->r0 = *(u32 *)(item_data + 8);
            ((GpuLinkTag *)&packet->tag)->len = 2;
            r = packet->r0;
            g = packet->g0;
            b = packet->b0;
            packet->r0 = r;
            packet->g0 = g;
            packet->b0 = b;
            packet->code = 106;

            packet->tag = (packet->tag & length_mask) |
                          (scratch->ordering_table[scratch->ot_index] & address_mask);
            scratch->ordering_table[scratch->ot_index] =
                                    (scratch->ordering_table[scratch->ot_index] & length_mask) |
                                    ((u32)packet & address_mask);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            tpage = (u16)GetTPage(0, 1, 0, 0);
            SetDrawMode(mode_packet, 0, 0, tpage, 0);

            mode_packet->tag = (mode_packet->tag & length_mask) |
                          (scratch->ordering_table[scratch->ot_index] & address_mask);
            mode_packet = (DR_MODE *)((u32)mode_packet & address_mask);
            scratch->ordering_table[scratch->ot_index] =
                                    (scratch->ordering_table[scratch->ot_index] & length_mask) |
                                    (u32)mode_packet;
        }

        {
            u8 *next_node = *(u8 **)(item_data - 8);

            if (next_node == 0)
                break;
            item_data = next_node + 0x20;
            coords = (u16 *)*(u8 **)(next_node + 8);
        }
    }

    ((GpuContext *)globals[0])->packetCursor = scratch->packet_cursor;
    return 0;
}


/* Moves and accelerates the sprite, shrinks and fades it, and expires it near the target or on timeout. */void move_and_shrink_fading_effect(R10_80170B0C_Actor *actor, ObjectPosition *vec, SpriteFrameState *sprite)
{
    s32 distance_x;
    s32 distance_y;
    u16 reduced_size;
    u16 sprite_size;

    vec->x.v += actor->pos[0];
    vec->y.v += actor->pos[1];
    vec->z.v += actor->pos[2];
    actor->pos[0] += actor->vel[0];
    actor->pos[1] += actor->vel[1];
    actor->pos[2] += actor->vel[2];

    distance_x = __builtin_abs(actor->x - vec->x.w.i);
    if (distance_x < 0x10) {
        distance_y = __builtin_abs(actor->y - vec->y.w.i);
        if (distance_y < 0x10) {
            NODE_HEADER(actor)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }

    sprite->color.c.r = actor->color[0] * actor->scale / actor->divisor;
    sprite->color.c.g = actor->color[1] * actor->scale / actor->divisor;
    sprite_size = sprite->scale_x;
    reduced_size = sprite_size - 0xC8;
    sprite_size = reduced_size;
    sprite->color.c.b = actor->color[2] * actor->scale / actor->divisor;
    if ((s16)reduced_size < 0) {
        sprite_size = 0;
    }
    sprite->scale_x = sprite_size;
    sprite->scale_y = sprite_size;
    actor->scale = (u16)actor->scale - 8;
    advance_sprite_animation_and_textures(sprite);
    if (actor->scale <= 0) {
        NODE_HEADER(actor)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a timed sprite offset from its owner with motion that converges toward the source position. */
void create_converging_fading_sprite(
    R10_80170CF8_S_80AC55DC_1 *origin, s16 effect_id, s32 effect_value, s16 duration,
    s32 offset_x, s32 offset_y, s32 offset_z)
{
    ObjectNodeHeader *node;
    R10_80170CF8_S_80AC55DC_2 *work;
    SpriteFrameState *sprite;
    u16 sprite_flags;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    s32 t;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        node->update_callback = ((u8 *)move_and_shrink_fading_effect);

        (node->position)->x.w.i =
            ((R10_80170CF8_S_80AC55DC_6 *)(origin->unk_08))->unk_02 + offset_x;
        (node->position)->y.w.i =
            ((R10_80170CF8_S_80AC55DC_6 *)(origin->unk_08))->unk_06 + offset_y;
        (node->position)->z.w.i =
            ((R10_80170CF8_S_80AC55DC_6 *)(origin->unk_08))->unk_0A + offset_z - 0x14;

        work = NODE_BODY(node);
        work->unk_36 = ((R10_80170CF8_S_80AC55DC_6 *)(origin->unk_08))->unk_02;
        work->unk_38 = ((R10_80170CF8_S_80AC55DC_6 *)(origin->unk_08))->unk_06;
        work->unk_3A = ((R10_80170CF8_S_80AC55DC_6 *)(origin->unk_08))->unk_0A;
        step_x = -(offset_x << 16) / (duration / 8);
        work->unk_40 = step_x / 2;
        step_y = -(offset_y << 16) / (duration / 8);
        work->unk_44 = step_y / 2;
        step_z = -(offset_z << 16) / (duration / 8);
        t = step_z / 2;
        work->unk_48 = t;
        t = step_x;
        if (t < 0) {
            t += 3;
        }
        work->unk_4C = t >> 2;
        work->unk_50 = step_y / 4;
        work->unk_54 = step_z / 4;

        work->unk_14 = effect_id;
        work->unk_32 = duration;
        work->unk_34 = duration;
        register_node(node, project_sprite_chain);

        sprite = node->sprite;
        sprite_flags = sprite->flags;
        sprite->tpage_abr = 0x20;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        sprite->flags = sprite_flags | 0xC;
        ((R10_80170CF8_S_80AC55DC_0 *)node)->unk_20 = effect_value;
        work->unk_08 = effect_value;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}


/* Creates a Snowman actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
void *spawn_snowman(s16 flags, s16 kind_id, s16 variant, s32 spawn_value)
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
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != 0) {
        result = NODE_BODY(object);
        object->update_callback = update_actor_callbacks_animation_and_ground;
        result->species = MONSTER_SNOWMAN;
        register_node(object, project_sprite_chain);

        {
            void *handler;

            part0 = object->position;
            handler = snowman_direction_frames;
            part0->z.w.i = spawn_value;
            part1 = object->sprite;
            kind = flags & 3;
            part1->tile_y = variant;
            result_copy = result;
            part1->frameTable = handler;
        }
        part1->tile_x = kind_id;

        if (kind == 1) {
            flags0 = result->flags14;
            flags1 = result->flags1C;
            flags0 |= 0x6000;
            flags1 |= 0x6000;
            result->flags14 = flags0;
            result->flags1C = flags1;
        } else if (kind >= 2) {
            flags0 = result->flags14;
            flags1 = result->flags1C;
            flags0 |= 0x2000;
            flags1 |= 0x2000;
            result->flags14 = flags0;
            result->flags1C = flags1;
        } else if (((flags & -4) << 16) == 0 &&
                   (result->flags14 & ACTOR_RESIST_SLEEP) == 0 &&
                   (generate_random_value() & 1) != 0) {
            set_or_clear_actor_status_slot(result, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
            part1->frameTable = snowman_alt_direction_frames;
        }

        initialize_actor_sprite_and_animation(object, part0, part1,(s16)(flags));
        result_copy->action_id = 0xFF;
        result_copy->route_room = -1;
        result_copy->unk_8C.handler = update_snowman_behavior;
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

    if (g_dungeon_status.flags & 0x2000) {
        ActorActionHandler early_callback;
        ActorRecord *early_actor;

        early_callback = actor->unk_8C.handler;
        if (early_callback == update_snowman_behavior) {
            early_actor = actor;
            early_callback(early_actor, motion, sprite, early_actor);
            return;
        }
        actor->movement_queue_state &= 0x7F;
        return;
    }

    old_direction = actor->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, motion, sprite, actor) != 0) {
        return;
    }

    callback = actor->unk_8C.handler;
    if (callback != 0) {
        callback(actor, motion, sprite, actor);
    }
    ((R10_80171104_ActorCallback *)snowman_callbacks)[actor->action_id](actor, motion, sprite, actor);

    if (actor->action_id != 0xE ||
        (sprite->flags & 0x40) ||
        (actor->flags1C & 0x20)) {
        shifted_direction = (s32)old_direction << 16;
    } else {
        if (((SpriteAnimationTableView *)sprite)->frame_table != snowman_direction_frames &&
            ((SpriteAnimationTableView *)sprite)->frame_table != snowman_frame_set_2 &&
            ((SpriteAnimationTableView *)sprite)->frame_table != snowman_frame_set &&
            ((SpriteAnimationTableView *)sprite)->frame_table != snowman_frame_set_3) {
            sprite->frameTable = snowman_direction_frames;
            select_sprite_entry(sprite,
                snowman_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
            actor->unk_9E = 0;
            actor->unk_A0.parts.low = 10;
        }

        if (((SpriteAnimationTableView *)sprite)->frame_table == snowman_direction_frames) {
            timer = actor->unk_9E;
            actor->unk_9E = timer + 1;
            if (timer >= actor->unk_A0.parts.low) {
                sprite->frameTable = snowman_frame_set_2;
                select_sprite_entry(sprite,
                    snowman_frame_set_2[((g_game_work.view.camera_rotation.parts.viewAngle + actor_copy->facing + 0x100) >> 9) & 7], 0);
                advance_sprite_animation_and_textures(sprite);
                actor->unk_A0.parts.low = 3;
            }
        }

        if (((SpriteAnimationTableView *)sprite)->frame_table == snowman_frame_set_2) {
            timer = actor->unk_A0.parts.low - 1;
            actor->unk_A0.parts.low = timer;
            if ((timer << 16) <= 0 &&
                (sprite->flags & 0xE000)) {
                sprite->frameTable = snowman_frame_set;
                select_sprite_entry(sprite,
                    snowman_frame_set[((g_game_work.view.camera_rotation.parts.viewAngle + actor_copy->facing + 0x100) >> 9) & 7], 0);
                advance_sprite_animation_and_textures(sprite);
                actor->unk_A0.parts.low = 6;
                actor->unk_90.value += 0xFFE00000;
                motion->velocity_z.v = 0;
                actor->fall_ticks = 0;
            }
        }

        if (((SpriteAnimationTableView *)sprite)->frame_table == snowman_frame_set) {
            timer = actor->unk_A0.parts.low - 1;
            actor->unk_A0.parts.low = timer;
            if ((timer << 16) <= 0 &&
                (sprite->flags & 0xE000)) {
                sprite->frameTable = snowman_frame_set_3;
                select_sprite_entry(sprite,
                    snowman_frame_set_3[((g_game_work.view.camera_rotation.parts.viewAngle + actor_copy->facing + 0x100) >> 9) & 7], 0);
                advance_sprite_animation_and_textures(sprite);
                actor->unk_A0.parts.low = 3;
            }
        }

        if (((SpriteAnimationTableView *)sprite)->frame_table != snowman_frame_set_3) {
            shifted_direction = (s32)old_direction << 16;
        } else {
            timer = actor->unk_A0.parts.low - 1;
            actor->unk_A0.parts.low = timer;
            if ((timer << 16) > 0) {
                shifted_direction = (s32)old_direction << 16;
            } else {
                if (sprite->flags & 0xE000) {
                    sprite->frameTable = snowman_direction_frames;
                    select_sprite_entry(sprite,
                        snowman_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor_copy->facing + 0x100)
                            >> 9) & 7], 0);
                    actor->unk_9E = 0;
                    actor->unk_A0.parts.low = 20;
                }
                shifted_direction = (s32)old_direction << 16;
            }
        }
    }

    if ((shifted_direction >> 16) != actor_copy->pending_turn_updates) {
        try_move_actor_to_valid_position(actor, motion, sprite, actor_copy);
    }

    flags = sprite->flags;
    if (!(flags & 0x8000)) {
        s16 view_index;
        s32 saved_direction;

        saved_direction = ((g_game_work.view.camera_rotation.parts.viewAngle + actor_copy->facing + 0x100) >> 9) & 7;
        view_index = saved_direction;
        view_index_copy = saved_direction;
        if (actor->sprite_direction != view_index) {
            animation = ((SpriteAnimationTableView *)sprite)->frame_table;
            if (animation != 0) {
                select_indirect_table_entry(sprite, animation[view_index], sprite->unk_04);
            }
            actor->sprite_direction = saved_direction;
        }

        if (dir_sprite_flag[view_index_copy] != 0) {
            sprite->flags |= 1;
        } else {
            sprite->flags &= 0xFFFE;
        }
        if (!(actor_copy->flags1C & 0x20)) {
            if (!(sprite->flags & 0x40)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= 0x7000;
        }
        apply_monster_koyaw_data(actor_copy->flags1C, &sprite->color.c.r);
    } else if (flags & 0x800) {
        sprite->flags = flags & 0x8FFF;
    } else {
        sprite->flags = flags | 0x7000;
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (actor->action_state_flags & 8) {
        actor->fall_ticks = 0;
    } else {
        motion->velocity_z.v += actor->fall_ticks * 0x14000;
        actor->fall_ticks++;
    }
    actor->unk_90.value += motion->velocity_z.v;

    if (!(actor->action_state_flags & 4)) {
        floor_height = ((s16)sample_terrain_surface_height(motion->x.unsigned_parts.integer, motion->y.unsigned_parts.integer,(s16)(actor_copy->ground_height - 0x20)));
        if (floor_height < 0x200) {
            actor_height = actor_copy->ground_height;
            if (actor->unk_90.parts.high + actor_height < floor_height) {
                actor_copy->flags1C &= 0xF7FFFFFF;
            } else {
                if (floor_height >= actor_height) {
                    actor->unk_90.value = 0;
                } else {
                    height_delta = floor_height - actor_copy->ground_height;
                    actor->unk_90.parts.high = height_delta;
                }
                motion->velocity_z.v = 0;
                actor_copy->flags1C |= 0x08000000;
                actor->fall_ticks = 0;
            }

            if (actor_copy->flags1C & 0x40000000) {
                actor_copy->flags1C &= 0xBFFFFFFF;
                floor_height = ((s16)sample_terrain_surface_height((sprite->tile_x << 6) | 0x20,
                                       (sprite->tile_y << 6) | 0x20,(s16)(actor_copy->ground_height - 0x20)));
                actor->unk_90.parts.high += actor_copy->ground_height - floor_height;
                actor_copy->ground_height = floor_height;
            }
        } else {
            actor_copy->flags1C &= 0xF7FFFFFF;
        }
    } else {
        actor_copy->flags1C &= 0xF7FFFFFF;
    }

    motion->z.w.i = actor_copy->ground_height + actor->unk_90.parts.high;
    sprite->flags |= 0x40;

    return;
}

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void update_snowman_behavior(ActorRecord *actor_arg, ObjectPosition *context_arg, SpriteFrameState *sprite_arg, ActorRecord *entity_arg) {
    u16 direction_aux;
    s32 tile_record;
    u16 action_state;
    u32 initial_flags = g_dungeon_status.flags;

    if (initial_flags & 0x1000) {
        actor_arg->action_id = 0xE;
        advance_snowman_stored_path(actor_arg, context_arg, sprite_arg, entity_arg);
        return;
    }

    if (entity_arg->mp == 0) {
        u8 *animations;

        advance_actor_pending_action(actor_arg, context_arg, sprite_arg, entity_arg);
        if (sprite_arg->frameTable == snowman_alt_direction_frames) {
            return;
        }
        animations = snowman_inactive_direction_frames;
        sprite_arg->frameTable = animations;
        select_sprite_entry(sprite_arg,
            animations[((g_game_work.view.camera_rotation.parts.viewAngle + entity_arg->facing + 0x100) >> 9) & 7],
            0);
        return;
    }

    if ((entity_arg->flags1C) & ACTOR_ASLEEP) {
        if (sprite_arg->frameTable == snowman_alt_direction_frames) {
            actor_arg->action_id = 0xD;
            actor_arg->action_phase = 1;
            actor_arg->unk_8C.word = 0;
            entity_arg->flags1C &= 0xFFFBFFFF;
            return;
        }
        if (reset_actor_action_state(actor_arg, context_arg, sprite_arg, snowman_inactive_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & 0x2000)) {
        if ((entity_arg->flags1C) & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor_arg, context_arg, sprite_arg, entity_arg);
            return;
        }

        {
            u32 current_state = actor_arg->action_id;
            u32 next_state;

            next_state = 0xE;
            if (current_state != next_state) {
                u8 *animations = snowman_direction_frames;

                if (sprite_arg->frameTable != animations) {
                    sprite_arg->frameTable = animations;
                    select_sprite_entry(sprite_arg,
                        animations[((g_game_work.view.camera_rotation.parts.viewAngle + entity_arg->facing + 0x100) >> 9) & 7],
                        0);
                }
                actor_arg->unk_9E = 0;
                actor_arg->unk_A0.parts.low = 0x14;
                actor_arg->action_id = next_state;
            }
        }

        actor_arg->action_state_flags &= 0xFFF3;

        if (entity_arg->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor_arg, context_arg, sprite_arg, snowman_hurt_direction_frames) != 0) {
                return;
            }
        }

        if ((entity_arg->flags1C) & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor_arg, context_arg, sprite_arg, entity_arg);
            update_snowman_parent_motion(actor_arg, context_arg, sprite_arg, entity_arg);
            sprite_arg->frameTable = snowman_direction_frames;
            select_sprite_entry(sprite_arg,
                snowman_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + entity_arg->facing + 0x100) >> 9) & 7],
                0);
            actor_arg->unk_90.value = 0;
            return;
        }

        if ((s16)can_entity_gain_level(entity_arg) != 0) {
            if ((s16)process_selected_actor_record(actor_arg, context_arg, sprite_arg, entity_arg) != 0) {
                wait_for_snowman_action_slot(actor_arg, context_arg, sprite_arg, entity_arg);
            }
        }
    }

    tile_record = find_active_rect_containing_point(sprite_arg->tile_x,
        sprite_arg->tile_y);
    sprite_arg->room_index = tile_record;

    if (entity_arg->pending_turn_updates > 0) {
        if ((entity_arg->flags1C) & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity_arg);
            return;
        }
        if ((sprite_arg->tile_x == reference_tile_object.tile_position.parts.tile_x && sprite_arg->tile_y == reference_tile_object.tile_position.parts.tile_y) ) {
            choose_snowman_move(actor_arg, context_arg, sprite_arg, entity_arg);
            return;
        }
        if (!(entity_arg->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & 0x2000) {
                if ((s16)check_entity_relation(entity_arg,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if ((s16)relink_snowman_path(actor_arg, context_arg, sprite_arg, 0) == 0) {
                return;
            }
            action_state = entity_arg->action_flags | 0x4000;
            entity_arg->action_flags = action_state;
            if (!(action_state & 0x8000)) {
                choose_snowman_move(actor_arg, context_arg, sprite_arg, entity_arg);
            return;
            }
        }

        switch (entity_arg->action_flags & ACTOR_ACTION_CODE_MASK) {
        case 8:
            if ((s16)try_snowman_attack(actor_arg, context_arg, sprite_arg, entity_arg) != 0) {
                return;
            }
            begin_snowman_attack(actor_arg, context_arg, sprite_arg, entity_arg);
            return;
        case 9:
            begin_snowman_action_and_spend_turn(actor_arg, context_arg, sprite_arg, entity_arg);
            return;
        case 5:
        case 6:
        case 7:
            {
                ActorRecord *player;
                s16 direction;

                direction = get_rounded_facing_and_rounding_flag((s16)sprite_arg->tile_x,(s16)sprite_arg->tile_y,(s16)(reference_tile_object.tile_position.parts.tile_x),(s16)(reference_tile_object.tile_position.parts.tile_y),
                    &direction_aux);
                player = primary_actor_record;
                entity_arg->facing = direction;
                if (player->action_id == 0x11) {
                    begin_actor_spell_action(actor_arg, context_arg, sprite_arg, snowman_spell_direction_frames, ((void *)update_snowman_behavior));
                    return;
                }
            }
            /* fallthrough */
        case 12:
            update_actor_status_and_mp(entity_arg);
            return;
        case 1:
        case 2:
        case 3:
            begin_actor_spell_action(actor_arg, context_arg, sprite_arg, snowman_spell_direction_frames, ((void *)update_snowman_behavior));
            return;
        default:
            choose_snowman_move(actor_arg, context_arg, sprite_arg, entity_arg);
            return;
        }
    }

    if (!((entity_arg->flags1C) & ACTOR_PLAYER_SIDE)) {
        s32 record_index = (s8)tile_record;

        if ((record_index < 0) ||
            !(dungeon_rooms[record_index].flags & 2)) {
            if (!((entity_arg->flags1C) & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if ((s16)test_neighbor_position_relation(
                        sprite_arg->tile_x, sprite_arg->tile_y,
                        reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y) != 0) {
                    entity_arg->facing = get_rounded_facing_and_rounding_flag((s16)sprite_arg->tile_x,(s16)sprite_arg->tile_y,(s16)(reference_tile_object.tile_position.parts.tile_x),(s16)(reference_tile_object.tile_position.parts.tile_y),
                        &direction_aux);
                }
            }
        }
    }
}

/* Advances one stored path step, updates occupied tiles and facing, and selects the movement animation and
 * delay. */
void advance_snowman_stored_path(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *path_actor = body;
    ActorRecord *state = actor;
    s32 move_flags;
    s16 heading;
    s16 move_result;
    s16 x;
    s32 y;

    if (((s8)state->movement_queue_state) <= 0) {
        return;
    }

    if (body->action_id != 0xF) {
        body->unk_90.value = 0;
        motion->velocity_z.v = 0;
        body->fall_ticks = 0;
    }

    if (state->movement_queue_state <= state->unk_8A) {
        return;
    }

    if (*(u8 **)&sprite->frameTable != snowman_move_direction_frames) {
        (sprite->frameTable) = snowman_move_direction_frames;
        select_sprite_entry(
            sprite,
            snowman_move_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9) & 7],
            0);
    }

    x = sprite->tile_x;
    y = sprite->tile_y;
    move_flags = 0x3000;
    if (state->flags1C & 0x2000) {
        move_flags = 0x300;
    }
    update_map_cell_flags_with_item_limit(x, y, move_flags);

    heading = get_rounded_facing_and_rounding_flag(
        x,
        y,
        state->path_x[state->unk_8A],
        state->path_y[state->unk_8A],
        &path_actor->action_state_flags);
    move_result = check_movement_clearance_and_height(heading, sprite, state, 0x20);

    sprite->tile_x =
        state->path_x[state->unk_8A];
    move_flags = 0x3000;
    sprite->tile_y =
        state->path_y[state->unk_8A];
    state->unk_8A++;

    {
        s32 next_x = sprite->tile_x;
        s32 next_y = sprite->tile_y;

        if (state->flags1C & 0x2000) {
            move_flags = 0x300;
        }
        cycle_map_cell_flags(next_x, next_y, move_flags);
    }

    state->facing = heading;
    if (move_result == 3) {
        if (!(g_dungeon_status.flags & 0x80) && !(sprite->flags & 0x8000)) {
            begin_snowman_step_animation(body, motion, sprite, state);
            body->unk_8C.word = 0;
        } else {
            body->action_id = 0xF;
            body->unk_8C.word = 0;
        }
    } else {
        body->action_id = 0xF;
        body->unk_8C.word = 0;
    }
    state->flags1C |= 0x40000000;
    if (g_dungeon_status.flags & 0x80) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    {
        s32 step_count = state->movement_queue_state;
        if (step_count > 0) {
            body->action_timer = 8 / step_count;
        }
    }
}

/* Chooses a clear step or attack, records the actor's path, and updates occupied tiles and movement
 * counts. */
void choose_snowman_move(ActorRecord *move_data, ObjectPosition *context, SpriteFrameState *position_data, ActorRecord *actor_data) {
    u16 dungeon_flags = g_dungeon_status.flags;
    s32 limit_detour = 0;
    s16 detour_check;
    s32 actor_flags;
    s32 trial_angle;
    s32 current_angle;   /* also receives the blocker lookups below: retail keeps them in one register */
    u16 turn_flags;
    s16 turn_index;
    s16 *turn_table;
    s32 step_offset;
    ActorRecord *blocker;

    if ((dungeon_flags & 0x4000) || (s8)actor_data->movement_queue_state >= 0) {
        if (actor_data->ai_mode >= 2 ||
            (s16)try_snowman_attack(move_data, context, position_data, actor_data) == 0) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if (g_dungeon_status.active_actor == actor_data) {
            actor_data->action_flags = 0xC008;
        }
        return;
    }
    if (!(dungeon_flags & 0x2000)) {
        return;
    }

    update_actor_proximity_flag(position_data, actor_data, 3, 6, &move_data->route_room);
    actor_flags = actor_data->flags1C;
    if (actor_flags & 0x410) {
        if (actor_flags & 0x400) {
            current_angle = (s32)find_adjacent_actor(actor_data,position_data->tile_x,position_data->tile_y);
            blocker = (ActorRecord *)current_angle;
            if (blocker != 0) {
                SpriteFrameState *blocker_sprite = NODE_HEADER(blocker)->sprite;
                s16 target_angle = ((s16)get_rounded_facing_and_rounding_flag((s16)position_data->tile_x,(s16)position_data->tile_y,(s16)(blocker_sprite->tile_x),(s16)(blocker_sprite->tile_y),
                    &move_data->action_state_flags));
                actor_data->facing = target_angle;
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
            if (!(actor_data->flags14 & 0x80000000)) {
                actor_data->flags14 |= 0x80000000;
                actor_data->facing +=
                    (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor_data,position_data->tile_x,position_data->tile_y,actor_data->facing) != 0) {
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
        }
    } else if (actor_flags & 0x2000) {
        if (!(actor_data->action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & 0x20000) {
                s16 target_angle;
                s32 target_x;
                s32 target_y;
                u16 *turn_data;
                {
                    TileObject *target_position = &reference_tile_object;
                    s32 target_facing = ((u16)primary_actor_record->facing);
                    s32 offset_index =
                        ((actor_data->approach_direction + ((s16)target_facing >> 9)) & 7) << 1;
                    target_x = target_position->tile_position.parts.tile_x +
                        (u16)dir_step_x[offset_index >> 1];
                    target_y = target_position->tile_position.parts.tile_y +
                        (u16)dir_step_y[offset_index >> 1];
                }

                if (position_data->tile_x == (u16)target_x &&
                    position_data->tile_y == (u16)target_y) {
                    actor_data->movement_queue_state &= 0x7F;
                    return;
                }

                turn_data = &move_data->action_state_flags;
                target_angle = ((s16)get_rounded_facing_and_rounding_flag((s16)position_data->tile_x,(s16)position_data->tile_y,(s16)((s16)target_x),(s16)((s16)target_y), turn_data));
                actor_data->facing = target_angle;
                if (((s16)check_movement_clearance_and_height((s16)(target_angle), position_data, actor_data, 0x20)) <= 0) {
                    actor_data->facing = ((s16)get_rounded_facing_and_rounding_flag((s16)position_data->tile_x,(s16)position_data->tile_y,(s16)(reference_tile_object.tile_position.parts.tile_x),(s16)(reference_tile_object.tile_position.parts.tile_y), turn_data));
                }
                if (((s16)test_neighbor_position_relation(
                        position_data->tile_x, position_data->tile_y,
                        reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y)) != 0) {
                    limit_detour = 1;
                }
            } else {
                select_actor_route_target((u8 *)position_data, move_data->route_room, (u8 *)actor_data,
                              &move_data->action_state_flags);
            }
        }
    } else if ((s8)position_data->room_index >= 0 &&
               dungeon_rooms[(s8)position_data->room_index].flags & ROOM_HOLY_BEAM) {
        select_actor_route_target((u8 *)position_data, move_data->route_room, (u8 *)actor_data,
                      &move_data->action_state_flags);
    } else if (!(actor_data->action_flags & ACTOR_ACTION_PENDING)) {
        current_angle = (s32)probe_directional_neighbor(actor_data,position_data->tile_x,position_data->tile_y,actor_data->facing);
        blocker = (ActorRecord *)current_angle;
        if (blocker != 0 &&
            (blocker->flags1C & ACTOR_PLAYER_SIDE) &&
            (s16)((s16)get_actor_height_difference(blocker, actor_data)) < 0x81) {
            if (((s16)check_diagonal_side_height(
                    (actor_data->facing >> 9) & 0xFFFF,(s16)position_data->tile_x,(s16)position_data->tile_y,(s16)((s16)(actor_data->ground_height - 0x20)))) != 0) {
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
        }

        if (actor_data->flags1C & ACTOR_PLAYER_AWARE) {
            TileObject *target_position = &reference_tile_object;
            actor_data->facing = ((s16)get_rounded_facing_and_rounding_flag((s16)position_data->tile_x,(s16)position_data->tile_y,(s16)(target_position->tile_position.parts.tile_x),(s16)(target_position->tile_position.parts.tile_y), &move_data->action_state_flags));
            if (((s16)test_neighbor_position_relation(
                    position_data->tile_x, position_data->tile_y,
                    target_position->tile_position.parts.tile_x, target_position->tile_position.parts.tile_y)) != 0) {
                if (((s16)get_actor_height_difference(primary_actor_record, actor_data)) < 0x81) {
                    if (((s16)check_diagonal_side_height(
                            (actor_data->facing >> 9) & 0xFFFF,(s16)position_data->tile_x,(s16)position_data->tile_y,(s16)((s16)(actor_data->ground_height - 0x20)))) != 0) {
                        actor_data->movement_queue_state &= 0x7F;
                        return;
                    }
                }
            }
        } else {
            select_actor_route_target((u8 *)position_data, move_data->route_room, (u8 *)actor_data,
                          &move_data->action_state_flags);
        }
    }

    turn_index = 0;
    turn_table = actor_turn_angle_offsets;

    do {
        turn_flags = move_data->action_state_flags;
        current_angle = actor_data->facing;
        if (turn_flags & 2) {
            trial_angle = current_angle - turn_table[turn_index];
        } else {
            trial_angle = current_angle + turn_table[turn_index];
        }

        if (((s16)check_movement_clearance_and_height((s16)(trial_angle), position_data, actor_data, 0x20)) > 0) {
            if (turn_index >= 3) {
                detour_check = limit_detour;
                if (detour_check != 0) {
                    actor_data->movement_queue_state &= 0x7F;
                    return;
                }
            }

            actor_data->facing = trial_angle;
            actor_data->path_x[actor_data->movement_queue_state & 0x7F] =
                position_data->tile_x;
            actor_data->path_y[actor_data->movement_queue_state & 0x7F] =
                position_data->tile_y;
            actor_data->movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                position_data->tile_x, position_data->tile_y,
                (actor_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

            {
                u8 *x_step;

                x_step = (u8 *)dir_step_x;
                step_offset = (actor_data->facing >> 8) & 0xE;
                x_step += step_offset;
                position_data->tile_x += *x_step;
                position_data->tile_y += *((u8 *)dir_step_y + step_offset);
            }

            cycle_map_cell_flags((s16)position_data->tile_x,(s16)position_data->tile_y,(u16)((actor_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000));
            break;
        }

        if (turn_index == 0 &&
            (reference_tile_object.tile_position.parts.tile_x != position_data->tile_x || reference_tile_object.tile_position.parts.tile_y != position_data->tile_y)) {
            if (((s16)check_entity_relation(actor_data,
                    NODE_BODY(primary_actor_record->previous_actor_header))) != 0) {
                do {
                    return;
                } while (0);
            }
        }

        turn_index++;
        if (turn_index >= 8) {
            break;
        }
    } while (1);

    if (turn_index >= 8) {
        actor_data->movement_queue_state &= 0x7F;
        actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        update_actor_status_and_mp(actor_data);
        return;
    }

    {
        actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        move_data->route_room = position_data->room_index;
        actor_data->pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_movement_count++;
    }
    if (actor_data->pending_turn_updates == 0) {
        actor_data->movement_queue_state &= 0x7F;
        return;
    }

    turn_index = ((s16)sample_terrain_surface_height(
        (position_data->tile_x << 6) | 0x20,
        (position_data->tile_y << 6) | 0x20,(s16)((s16)(actor_data->ground_height - 0x20))));
    if (turn_index < 0x200) {
        actor_data->ground_height = turn_index;
    }
}

/*
 * Sets action state 0x10, selects camera-relative snowman step frames, and clears the action tick,
 * counter, substate, and linked action field.
 */
void begin_snowman_step_animation(ActorRecord *actor_state, ObjectPosition *action_state, SpriteFrameState *sprite, ActorRecord *orientation) {
    actor_state->action_id = 0x10;
    actor_state->action_phase = 0;
    sprite->frameTable = snowman_frame_set_2;
    select_sprite_entry(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + orientation->facing + 0x100)
        >> 9) & 7) + snowman_frame_set_2), 0);
    actor_state->unk_90.value = 0;
    action_state->velocity_z.v = 0;
    actor_state->fall_ticks = 0;
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s32 try_snowman_attack(ActorRecord *action_state, ObjectPosition *motion_param, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *neighbor;
    u16 status_flags;
    u8 actor_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    actor_flags = actor->movement_queue_state;
    actor_flags &= 0x7F;
    actor->movement_queue_state = actor_flags;
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->facing);
    if ((check_entity_interaction_compatibility(actor, neighbor) << 16) == 0) {
        return 0;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & 0x2000) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (status_flags & 8)) {
        return -1;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + 0x40) >= 0x81U) {
        return 0;
    }
    if ((try_claim_dungeon_action_slot(actor) << 16) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), motion_param, 8, 0x300);
    if ((try_claim_dungeon_action_slot(actor) << 16) == 0) {
        action_state->action_id = 0x11;
        action_state->action_phase = 0;
        action_state->unk_8C.handler = 0;
        actor->accuracy = 0x7C;
        actor->attack_bonus = 0;
        sprite->frameTable = snowman_direction_frames;
        select_sprite_entry(sprite, (snowman_direction_frames)[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        actor->pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        return 1;
    }
    return -1;
}


/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_snowman_attack(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state = actor->movement_queue_state & 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && ((try_claim_dungeon_action_slot(actor) << 0x10) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), action_context, 8, 0x300);
        if ((try_claim_dungeon_action_slot(actor) << 0x10) == 0) {
            action_state->action_id = 0x11;
            action_state->unk_8C.word = 0;
            action_state->action_phase = 0;
            sprite->frameTable = snowman_direction_frames;
            select_sprite_entry(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7)
                + snowman_direction_frames), 0);
            actor->pending_turn_updates = actor->pending_turn_updates - 1;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
            actor->accuracy = 0x7C;
            actor->attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s32 relink_snowman_path(ActorRecord *actor, ObjectPosition *primary_context, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = (s16)relink_entity_and_clear_high_flag(primary_context, secondary_context, entity, 3, 6, &entity->route_room);
    if (state_type < 0) return 0;
    if ((force_move << 0x10) != 0) {
        choose_snowman_move(entity, primary_context, secondary_context, entity);
        result = 0;
        return result;
    }
    switch (state_type) {
    case 0:
        entity->action_id = 0xE;
        update_actor_status_and_mp(entity);
        result = 0;
        return result;
    case 2:
        choose_snowman_move(entity, primary_context, secondary_context, entity);
        result = 0;
        return result;
    case 1:
        entity->movement_queue_state &= 0x7F;
        if ((has_pending_dungeon_activity(entity) << 0x10) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->movement_queue_state &= 0x7F;
        if ((g_dungeon_status.flags & 8) == 0) {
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
 * On completed movement, spends MP and advances status timers, then resumes Snowman behavior and
 * clears its timer only after a positive signed floor-trap check. /
 */
void move_snowman_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *entity = body;
    void *check_value = sprite;
    void *actor_value = actor;

    if (update_actor_movement_to_tile(entity, motion, check_value, actor_value) != 0) {
        spend_actor_mp(actor_value, 4);
        advance_status_timers(actor_value);
        if ((check_actor_floor_trap(check_value, actor_value) << 16) > 0) {
            do {
                entity->unk_8C.word_ptr = ((void *)update_snowman_behavior);
            } while (0);
            entity->unk_90.value = 0;
        }
    }
}

/* Hops to the destination tile, updates landing animation, spends MP, and checks for a floor trap. */
void hop_snowman_to_tile(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *map_entity, ActorRecord *actor) {
    s32 state;
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 action_ticks;
    s32 actor_flags;
    u16 direction_aux;
    DungeonGlobalStatus *globals;

    state = action->action_phase;
    switch (state) {
    case 0:
        if (!(map_entity->flags & 0x6000)) {
            break;
        }
        map_entity->frameTable = snowman_hop_direction_frames;
        select_sprite_entry(
            map_entity,
            snowman_hop_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        action->action_state_flags |= 8;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        action->unk_9E = 5;
        action->unk_A4.value = 0;
        action->action_phase++;

    case 1:
        move_ticks = action->unk_9E;
        action->unk_90.value -= action->unk_A4.value;
        if (move_ticks != 0) {
            target_x = map_entity->tile_x;
            pos_x = motion->x.w.i;
            target_x <<= 6;
            pos_x -= 0x20;

            motion->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = motion->y.w.i;
            pos_y -= 0x20;
            motion->velocity_y.v =
                (((map_entity->tile_y << 6) - pos_y) << 16) /
                action->unk_9E;

            action->unk_A4.value =
                (-rsin(action->unk_9E * 0x199)) << 10;
        }

        height = action->unk_90.value;
        arc_offset = action->unk_A4.value;
        next_move_ticks = (u16)action->unk_9E;
        height += arc_offset;
        next_move_ticks -= 1;
        action->unk_9E = next_move_ticks;
        action->unk_90.value = height;
        if ((next_move_ticks << 16) < 0) {
            action->unk_90.value = 0;
            action->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            action->action_phase++;
        }

    case 2:
        if (actor->flags1C & ACTOR_GROUNDED) {
            action->action_state_flags &= 0xFFF7;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, map_entity->tile_x, map_entity->tile_y);
            map_entity->frameTable = snowman_frame_set_3;
            select_sprite_entry(
                map_entity,
                snowman_frame_set_3[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            action->action_phase++;
        }
        break;

    case 3:
        if (*(u8 * *)&map_entity->frameTable == snowman_direction_frames) {
            break;
        }
        map_entity->frameTable = snowman_direction_frames;
        select_sprite_entry(
            map_entity,
            snowman_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        break;
    }
    action_ticks = (u16)action->action_timer - 1;
    action->action_timer = action_ticks;
    if ((action_ticks << 16) > 0) {
        return;
    }

    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, map_entity->tile_x, map_entity->tile_y);
    spend_actor_mp(actor, 4);
    advance_status_timers(actor);

    globals = &g_dungeon_status;
    if (globals->activity_counts.parts.pending_movement_count != 0) {
        (*(u16 *)&globals->activity_counts.parts.pending_movement_count)--;
    }

    actor_flags = actor->flags1C;
    if (actor_flags & 0x2000) {
        if (actor->action_flags & ACTOR_ACTION_PENDING) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & 0x410)) {
        if (actor_flags & 0x20000) {
            actor->facing = get_rounded_facing_and_rounding_flag(
                map_entity->tile_x,
                map_entity->tile_y,
                reference_tile_object.tile_position.parts.tile_x,
                reference_tile_object.tile_position.parts.tile_y,
                &direction_aux);
        }
    }
    if ((check_actor_floor_trap(map_entity, actor) << 16) > 0) {
        action->unk_8C.address = &update_snowman_behavior;
        on_actor_status_updated(actor);
    }
}

/*
 * Runs update_linked_actor_motion and installs update_snowman_behavior only when it succeeds and
 * the signed floor-trap check returns positive.
 */
void update_snowman_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && ((check_actor_floor_trap(sprite, actor) << 0x10) > 0)) {
        body->unk_8C.address = &update_snowman_behavior;
    }
}

/* Times an attack animation and sound, applies damage, spends MP, and restores actor movement. */
void advance_timed_attack_animation_and_damage(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 timer;
    s32 state;

    state = action->action_phase;
    switch (state) {
    case 0:
        if (sprite->flags & 0x8000) {
            action->action_phase = 3;
            sprite->flags |= 0x6000;
            resolve_attack_damage_and_effects(actor, sprite,actor->facing,(s16)(1));
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        action->action_timer = 0;
        action->action_phase++;
        return;
    case 1:
        timer = action->action_timer + 1;
        action->action_timer = timer;
        if (((s16)timer == 4) || (sprite->flags & 0x8000)) {
            u8 *direction_table = snowman_attack_frames;

            sprite->frameTable = direction_table;
            select_sprite_entry(sprite,
                          direction_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                          0);
            action->action_timer = 0;
            action->action_phase++;
            return;
        }
        return;
    case 2:
        timer = action->action_timer + 1;
        action->action_timer = timer;
        if (((s16)timer == 7) || (sprite->flags & 0x8000)) {
            resolve_attack_damage_and_effects(actor, sprite,actor->facing,(s16)(1));
            action->action_timer = 0;
            action->action_phase++;
        }
        if (action->action_timer == 5) {
            play_sound_if_enabled(0x808);
            return;
        }
        return;
    case 3:
        if (sprite->flags & 0xE000) {
            spend_actor_mp(actor, 0x100);
            action->unk_8C.address = ((u8 *)update_snowman_behavior);
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    }
}

/* Starts a targeted spell effect, emits converging particles, and restores actor status after the
 * animation. */
void advance_snowman_spell_action(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *tile_arg, ActorRecord *action) {
    s16 particle_index;
    s32 offset_y;
    s32 offset_x;
    void *target_obj;
    u8 *kind_data;
    s32 state;
    s16 effect_flags;
    s16 action_dep;

    state = actor->action_phase;
    effect_flags = 0;
    switch (state) {
    case 0:
    if (action->flags1C & ACTOR_PLAYER_SIDE) {
        u32 kind = (action->action_flags & ACTOR_ACTION_CODE_MASK) - 1;

        switch (kind) {
        case 6:
            effect_flags = 1;
        case 2:
            goto kind_3;
        case 5:
            effect_flags = 1;
        case 1:
            goto kind_2;
        case 4:
            effect_flags = 1;
        case 0:
            goto kind_1;
        case 3:
        default:
            goto kind_default;
        }
    } else {
        switch (action->action_flags & ACTOR_ACTION_CODE_MASK) {
        case 2:
            goto kind_2;
        case 1:
            goto kind_1;
        case 3:
            goto kind_3;
        default:
            goto kind_default;
        }
    }

kind_3:
    kind_data = &action->abilities[2].id;
    goto use_kind;
kind_2:
    kind_data = &action->abilities[1].id;
    goto use_kind;
kind_1:
    kind_data = &action->abilities[0].id;
    goto use_kind;
kind_default:
    kind_data = 0;

use_kind:
    if (*kind_data != 0) {
        actor->action_state_flags =
            actor->action_state_flags & 0xFF7F;
        if (effect_flags) {
            target_obj = primary_actor_record;
            action->target = target_obj;
            state = (s32)*(u8 * *)&NODE_HEADER(target_obj)->sprite;
            action->target_tile_x = ((u8 *)state)[0x24];
            action->target_tile_y = ((u8 *)state)[0x25];
        } else {
            u8 *kind_table;
            u8 kind;
            u8 *kind_entry;

            kind = *kind_data;
            kind_table = (u8 *)item_action_definitions;
            kind_entry = ((u32)(kind * 20) + kind_table);

            if (kind_entry[0x12] == 2) {
                target_obj = action->target;
                if (target_obj != 0) {
                    state = (s32)*(u8 * *)&NODE_HEADER(target_obj)->sprite;
                    action->target_tile_x = ((u8 *)state)[0x24];
                    action->target_tile_y = ((u8 *)state)[0x25];
                }
            } else {
                s8 x;
                s8 y;

                action->target = scan_actor_along_heading(action, tile_arg->tile_x, tile_arg->tile_y,
                              action->facing, 0x10);
                x = action->target_tile_x;
                y = action->target_tile_y;
                x = abs(x);
                y = abs(y);
                action->target_tile_x = x;
                action->target_tile_y = y;
            }
        }
        if (create_actor_spell_effect(action, kind_data,(s16)(effect_flags), (u8 *)actor + 0x98)) {
            actor->action_timer = 0x18;
            actor->unk_9E = 4;
            actor->action_phase++;
            return;
        }
        return;
    }

    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, tile_arg->tile_x, tile_arg->tile_y);
    {
        ActorRecord *active_actor = primary_actor_record;
        g_dungeon_status.active_actor = 0;
        active_actor->unk_A4.halves.high.u--;
    }
    advance_status_timers(action);
    (*(u8 *)&action->pending_turn_updates)--;
    actor->unk_8C.address = ((u8 *)update_snowman_behavior);
    action->target_tile_y = 0;
    action->target_tile_x = 0;
    action->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return;

case 1:
    if (get_cd_command_queue_depth()) {
        tile_arg->flags |= 0x800;
        return;
    }
    tile_arg->flags &= 0xF7FF;
    actor->action_phase++;
    play_sound_if_enabled(0x703);

case 2:
    particle_index = 0;
    do {
        effect_flags = rand() & 0xFF;
        effect_flags |= 0x80;
        offset_x = (s16)((rand() & 0x7F) - 0x40);
        offset_y = (s16)((rand() & 0x7F) - 0x40);
        create_converging_fading_sprite((u8 *)actor - 0x20, 0, 0x00808080, effect_flags, offset_x, offset_y,
                   (s16)((rand() & 0x7F) - 0x40));
        particle_index++;
    } while (particle_index < 5);

    actor->unk_9E--;
    if (actor->unk_9E == 1) {
        tile_arg->flags |= 0x800;
    }
    if (actor->action_timer == 5) {
        tile_arg->flags &= 0xF7FF;
    }
    actor->action_timer--;
    if (actor->action_timer > 0 &&
        !(tile_arg->flags & 0xE000)) {
        return;
    }
    actor->action_state_flags |= 0x80;
    actor->action_phase++;
    tile_arg->flags |= 0x800;
    actor->action_timer = 0x14;
    return;

case 3:
    kind_data = ((u8 *)(&g_dungeon_status));
    if (((R10_80173280_S_80173280_7 *)kind_data)->unk_0C == 0) {
        actor->action_timer = 0;
    }
    actor->action_timer--;
    if (actor->action_timer <= 0) {
        actor->action_timer = 0;
        tile_arg->flags &= 0xF7FF;
    }
    if (!(tile_arg->flags & 0xE000)) {
        return;
    }
    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, tile_arg->tile_x, tile_arg->tile_y);
    if (*(u8 **)&tile_arg->frameTable != snowman_direction_frames) {
        u8 *frame_table = snowman_direction_frames;
        (tile_arg->frameTable) = frame_table;
        select_sprite_entry(tile_arg,
            frame_table[((g_game_work.view.camera_rotation.parts.viewAngle + action->facing + 0x100) >> 9) & 7],
            0);
        tile_arg->flags &= 0xF7FF;
    }
    if (((R10_80173280_S_80173280_7 *)kind_data)->unk_0C != 0) {
        return;
    }
    ((R10_80173280_S_80173280_7 *)kind_data)->unk_0A--;
    actor->unk_8C.address = ((u8 *)update_snowman_behavior);
    advance_status_timers(action);
    action->target_tile_y = 0;
    action->target_tile_x = 0;
    (*(u8 *)&action->pending_turn_updates)--;
    action->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
const Resource10DirectionOffset D_80170854[8] = {
    { 1, 0 },
    { 1, 1 },
    { 0, 1 },
    { -1, 1 },
    { -1, 0 },
    { -1, 65535 },
    { 0, 65535 },
    { 1, 65535 }
};
const Resource10DirectionOffset oscillating_effect_directions[8] = {
    { 16, 0 },
    { 13, 13 },
    { 0, 16 },
    { -13, 13 },
    { -16, 0 },
    { -13, 65523 },
    { 0, 65520 },
    { 13, 65523 }
};

/* Applies a value change and directional displacement, then returns the actor to its tile and restores
 * movement. */
void advance_snowman_hit_recoil(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *entity, ActorRecord *actor) {
    s32 state;

    state = action->action_phase;
    switch (state) {
    case 0:
        apply_clamped_actor_value_delta(actor);
        action->action_timer = 4;
        action->action_phase++;
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, entity, snowman_defeat_direction_frames);
            return;
        }
        if (!(entity->flags & 0x8000)) {
            return;
        }
        action->action_timer = 0;
        action->action_phase = 3;
        return;

    case 1:
    {
        s16 frames_left;

        frames_left = action->action_timer - 1;
        action->action_timer = frames_left;
        if (frames_left > 0) {
            motion->velocity_x.v =
                dir_step_x[(actor->movement_facing >> 9) & 7] << 19;
            motion->velocity_y.v =
                dir_step_y[(actor->movement_facing >> 9) & 7] << 19;
            return;
        }
        if (frames_left != 0) {
            return;
        }
        motion->velocity_x.v =
            dir_step_x[(actor->movement_facing >> 9) & 7] << 18;
        motion->velocity_y.v =
            dir_step_y[(actor->movement_facing >> 9) & 7] << 18;
        action->action_timer = 6;
        action->action_phase++;
        return;
    }

    case 2:
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, entity, snowman_defeat_direction_frames);
            return;
        }
        {
            s16 return_frames;
            s32 origin_y;
            u16 previous_frames;

            return_frames = (action->action_timer);
            if (return_frames != 0) {
                motion->velocity_x.v =
                    (((entity->tile_x << 6) - ({ motion->x.w.i - 0x20; })) << 16) / return_frames;
                origin_y = motion->y.w.i - 0x20;
                motion->velocity_y.v =
                    (((entity->tile_y << 6) - origin_y) << 16) /
                    action->action_timer;
            }
            previous_frames = action->action_timer;
            action->action_timer = previous_frames - 1;
            if ((s32)(previous_frames << 16) > 0) {
                return;
            }
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            action->action_phase++;
            return;
        }

    case 3:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, entity->tile_x, entity->tile_y);
        if (entity->frameTable == snowman_hurt_direction_frames) {
            u8 *direction_table;

            direction_table = snowman_direction_frames;
            entity->frameTable = direction_table;
            select_sprite_entry(entity,
                direction_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
        }
        {
            s32 entity_ref;

            entity_ref = ((s32)g_dungeon_status.pending_display_owner);
            if (entity_ref == (s32)((u8 *)actor - 0x20)) {
                g_dungeon_status.pending_display_owner = entity_ref & 0x7FFFFFFF;
            }
        }
        action->unk_8C.address = ((void *)update_snowman_behavior);
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void remove_defeated_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_defeat_removal(body, motion, sprite, actor);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void shrink_hopping_snowman(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor)
{
    update_actor_hop_and_shrink(state, motion, position, actor);
}

void advance_snowman_removal(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor)
{
    advance_actor_removal(state, motion, position, actor);
}

/* Runs update_actor_hop_and_grow and installs update_snowman_behavior when it returns nonzero. */
void grow_hopping_snowman(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (update_actor_hop_and_grow(state, motion, position, actor)) {
        state->unk_8C.handler = update_snowman_behavior;
    }
}

/* Waits for a status effect to clear, updates actor status and activity counts, then restores movement. */
void advance_snowman_status_action(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite_in, ActorRecord *actor_in) {
    s32 state;
    void *actor_to_check;
    DungeonGlobalStatus *status;
    s32 actor_flags;

    state = action->action_phase;
    switch (state) {
    case 0:
        if (!(sprite_in->flags & 0xE000)) {
            return;
        }
        (sprite_in->frameTable) = snowman_alt_direction_frames;
        select_sprite_entry(sprite_in,
            snowman_alt_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor_in->facing + 0x100) >> 9) & 7],
            0);
        {
            DungeonGlobalStatus *counter_base;

            counter_base = &g_dungeon_status;
            counter_base->activity_counts.parts.pending_action_count =
                ((u16)counter_base->activity_counts.parts.pending_action_count) - 1;
        }
        action->action_phase++;
        return;

    case 1:
        if ((get_entity_effect_value(actor_in, STATUS_SLEEP) << 16) != 0) {
            status = &g_dungeon_status;
            if (status->flags & 0x1000) {
                return;
            }
            if (actor_in->hp_delta != 0) {
                if (begin_ready_actor_directional_action(action, context, sprite_in, 0) != 0) {
                    return;
                }
            }
            if (actor_in->mp == 0) {
                if (status->flags & 0x2008) {
                    return;
                }
                advance_actor_pending_action(action, context, sprite_in, actor_in);
                return;
            }
            if ((has_pending_actor_or_turn_action(actor_in) << 16) != 0) {
                return;
            }
            actor_flags = actor_in->flags1C;
            if (actor_flags & 0x100) {
                begin_pushed_actor_move(action, context, sprite_in, actor_in);
                return;
            }
            if (actor_flags & 0x80000) {
                begin_actor_move_to_target_facing(action, context, sprite_in, actor_in);
                update_snowman_parent_motion(action, context, sprite_in, actor_in);
                return;
            }
            if (actor_in->pending_turn_updates == 0) {
                return;
            }
            if ((has_pending_actor_or_turn_action(actor_in) << 16) != 0) {
                if ((check_entity_relation(actor_in,
                        NODE_BODY(primary_actor_record->previous_actor_header)) << 16) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor_in);
            on_actor_status_updated(actor_in);
            if ((get_entity_effect_value(actor_in, STATUS_SLEEP) << 16) != 0) {
                s8 coordinate = ((s8)(sprite_in->room_index));
                TileObject *origin = &reference_tile_object;
                s32 probe_result;

                if ((coordinate != origin->room_index) || (coordinate < 0)) {
                    probe_result = ((s16)get_tile_chebyshev_distance(origin, sprite_in));
                    actor_to_check = actor_in;
                    if (probe_result < 2) {
                        if (!(generate_random_value() & 7)) {
                            clear_slots_of_type(actor_in, STATUS_SLEEP);
                        }
                        actor_to_check = actor_in;
                    }
                } else {
                    if (!(generate_random_value() & 7)) {
                        clear_slots_of_type(actor_in, STATUS_SLEEP);
                    }
                    actor_to_check = actor_in;
                }
            } else {
                actor_to_check = actor_in;
            }
            if ((get_entity_effect_value(actor_to_check, STATUS_SLEEP) << 16) != 0) {
                return;
            }

            (sprite_in->frameTable) = snowman_frame_set_1;
            select_sprite_entry(sprite_in,
                snowman_frame_set_1[((g_game_work.view.camera_rotation.parts.viewAngle + actor_in->facing + 0x100) >> 9) & 7],
                0);
            if (sprite_in->flags & 0x8000) {
                action->unk_8C.address = ((void *)update_snowman_behavior);
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;

            action->action_phase++;
            return;
        }
        (sprite_in->frameTable) = snowman_frame_set_1;
        select_sprite_entry(sprite_in,
            snowman_frame_set_1[((g_game_work.view.camera_rotation.parts.viewAngle + actor_in->facing + 0x100) >> 9) & 7],
            0);
        if (sprite_in->flags & 0x8000) {
            action->unk_8C.address = ((void *)update_snowman_behavior);
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;

        action->action_phase++;
        return;

    case 2:
        if (!(sprite_in->flags & 0xE000)) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        action->unk_8C.address = ((void *)update_snowman_behavior);

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void advance_snowman_mp_action(ActorRecord *actor_in, ObjectPosition *position, SpriteFrameState *target, ActorRecord *entity_in) {
    ActorRecord *entity = entity_in;
    s32 state;
    s32 entity_flags;
    s32 direction;
    DungeonGlobalStatus *shared_state;
    state = actor_in->action_phase;
    switch (state) {
    case 0:
    if (!(target->flags & 0xE000)) {
        return;
    }
    {
        DungeonGlobalStatus *shared_counter;

        shared_counter = &g_dungeon_status;
        shared_counter->activity_counts.parts.pending_action_count--;
    }
    target->frameTable = snowman_alt_direction_frames;
    direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
    select_sprite_entry(target, snowman_alt_direction_frames[direction & 7], 0);
    actor_in->action_phase++;
    return;

    case 1:
    if (entity->mp != 0) {
        DungeonGlobalStatus *shared_counter;

        target->frameTable = snowman_frame_set_1;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
        select_sprite_entry(target, snowman_frame_set_1[direction & 7], 0);
        shared_counter = &g_dungeon_status;
        shared_counter->activity_counts.parts.pending_action_count++;
        actor_in->action_phase++;
        return;
    } else {
        shared_state = &g_dungeon_status;
        if (shared_state->flags & 0x1000) {
            return;
        }
        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor_in, position, target, 0) != 0) {
                return;
            }
        }
        if ((has_pending_actor_or_turn_action(entity) << 16) != 0) {
            return;
        }
        entity_flags = entity->flags1C;
        if (entity_flags & 0x100) {
            begin_pushed_actor_move(actor_in, position, target, entity);
            return;
        }
        if (entity_flags & 0x80000) {
            begin_actor_move_to_target_facing(actor_in, position, target, entity);
            update_snowman_parent_motion(actor_in, position, target, entity);
            return;
        }
        if (entity->pending_turn_updates == 0) {
            return;
        }
        if ((has_pending_actor_or_turn_action(entity) << 16) != 0) {
            {
                ObjectNodeHeader *previous_node;
                void *previous_body;
                ActorRecord *previous_actor;

                previous_node = primary_actor_record->previous_actor_header;
                previous_body = NODE_BODY(previous_node);
                previous_actor = previous_body;
                if ((check_entity_relation(entity,
                        previous_actor) << 16) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(entity);
        } else {
            update_actor_status_and_mp(entity);
        }
        on_actor_status_updated(entity);
        if (entity->mp == 0) {
            return;
        }
        target->frameTable = snowman_frame_set_1;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
        select_sprite_entry(target, snowman_frame_set_1[direction & 7], 0);
        shared_state->activity_counts.parts.pending_action_count++;
    }
    actor_in->action_phase++;
    return;

    case 2:
    if (!(target->flags & 0xE000)) {
        return;
    }
    {
        DungeonGlobalStatus *shared_counter;

        shared_counter = &g_dungeon_status;
        shared_counter->activity_counts.parts.pending_action_count--;
    }
    actor_in->unk_8C.address = &update_snowman_behavior;

    return;
    default:
        return;
    }
}

/*
 * Resumes the main actor handler after parent motion completes and the signed floor-trap check is
 * positive; during motion, restores movement frames when the alternate table is active and flags
 * 0x208 are clear.
 */
void update_snowman_parent_motion(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
 if(update_actor_transform_from_parent(state,motion,sprite,actor)!=0) {
  if((check_actor_floor_trap(sprite,actor)<<16)>0) state->unk_8C.handler=update_snowman_behavior;
 } else if(sprite->frameTable==snowman_alt_direction_frames && !(actor->flags1C&0x208)) {
  sprite->frameTable=snowman_move_direction_frames;
  select_sprite_entry(sprite,snowman_move_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle+actor->facing+0x100)>>9)&7],0);
 }
}

/*
 * Runs update_thrown_actor_travel and installs update_snowman_behavior only when it succeeds and
 * the signed floor-trap check returns positive.
 */
void update_thrown_snowman(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic) {
    if (update_thrown_actor_travel(state, entity, position, graphic)) {
        if ((s16)check_actor_floor_trap(position, graphic) > 0) {
            state->unk_8C.handler = update_snowman_behavior;
        }
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_snowman_behavior when it returns
 * nonzero.
 */
void settle_snowman_on_tile(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(state, motion, position, actor)) {
        state->unk_8C.handler = update_snowman_behavior;
    }
}

/* Runs update_spinning_actor_fall and installs update_snowman_behavior when it returns nonzero. */
void resume_snowman_after_spinning_fall(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (update_spinning_actor_fall(state, motion, position, actor)) {
        state->unk_8C.handler = update_snowman_behavior;
    }
}

/* Runs update_actor_fade_in and installs update_snowman_behavior when it returns nonzero. */
void fade_in_snowman(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (update_actor_fade_in(state, motion, position)) {
        state->unk_8C.handler = update_snowman_behavior;
    }
}

/* Finds actors at the target tile and height, resolves attack damage, and bursts particles for kinds
 * 0x33-0x36. */
void resolve_snowman_attack_at_tile(void *node, s32 target_x, s32 target_y, s32 target_height)
{
    R10_8017442C_OffsetTable offsets = (*(R10_8017442C_OffsetTable *)&D_80170854);
    void *head = node;
    register R10_8017442C_S_801745BC_4 *owner = head;
    s32 match_x = target_x;
    s32 match_y;
    register void *owner_data = ((R10_8017442C_S_801745BC_0_pre *)head)[-1].unk_04;
    void *next_link = ((R10_8017442C_S_801745BC_0 *)head)->unk_5C;
    R10_8017442C_S_801745BC_5 *position = ((R10_8017442C_S_801745BC_0_pre *)head)[-1].unk_00;
    u16 height_arg = target_height;
    s32 center_height;
    s32 low_height;

    node = (u8 *)next_link + 0x20;
    match_y = target_y;

    if (node != head) {
        center_height = (s32)(height_arg << 16) >> 16;
        low_height = center_height - 0x40;
        do {
            R10_8017442C_S_801745BC_2 *node_data = ((R10_8017442C_S_801745BC_1_pre *)node)[-1].unk_04;
            R10_8017442C_S_801745BC_3 *node_position = ((R10_8017442C_S_801745BC_1_pre *)node)[-1].unk_00;
            s32 height;

            if ((node_data->unk_24 == (match_x & 0xFFFF)) &&
                (node_data->unk_25 == (match_y & 0xFFFF))) {
                height = node_position->unk_0A;
                if (((center_height + 0x40) >= height) && (low_height < height)) {
                    R10_8017442C_S_801745BC_1 *current = node;
                    if ((u32)(current->unk_13 - 0x33) < 4U) {
                        u16 angle;
                        R10_8017442C_OffsetPair *offset;

                        current->unk_28 = 0;
                        current->unk_64 = -1;
                        initialize_timed_motion_step((u16)(6), 0xC);
                        target_y = 0x601;
                        if (current->unk_13 == 0x34) {
                            target_y = 0x80B;
                        }
                        play_sound_if_enabled(target_y);

                        angle = owner->unk_2A;
                        offset = (R10_8017442C_OffsetPair *)((u8 *)&offsets +
                            (((s16)angle >> 7) & 0x1C));
                        spawn_radial_particle_burst((s16)((s16)(position->unk_02 + (offset->x * 32))),(s16)((s16)(position->unk_06 +
                                  ((s32)(offset->y << 16) >> 11))),(s16)((s16)(position->unk_0A - 0x20)),(s16)(owner->unk_14),
                            (s32)(s16)angle);
                    } else {
                        resolve_attack_damage_and_effects(owner, owner_data,(s16)((s16)owner->unk_2A),(s16)(1));
                    }
                }
            }
            node = (u8 *)((R10_8017442C_S_801745BC_1 *)node)->unk_5C + 0x20;
        } while (node != head);
    }

}

/* Prepares the owner's attack for actors at the target tile and height, excluding kinds 0x33-0x36. */
void prepare_directional_attacks_for_neighbor_entities(ActorRecord *node, s32 tile_x, s32 tile_y, s16 target_height)
{
    s32 match_x = tile_x;
    s32 match_y = tile_y;
    ActorRecord *head = node;
    ActorRecord *actor = head;
    void *owner;

    owner = ((R10_80174670_S_80174800_0_pre *)head)[-1].unk_00;
    node = NODE_BODY(actor->next_actor_header);
    while (node != head) {
        R10_80174670_S_80174800_2 *tile = ((R10_80174670_S_80174800_1_pre *)node)[-1].unk_04;
        R10_80174670_S_80174800_3 *height_data = ((R10_80174670_S_80174800_1_pre *)node)[-1].unk_00;
        s16 height;

        if ((tile->unk_24 == (match_x & 0xFFFF)) &&
            (tile->unk_25 == (match_y & 0xFFFF)) &&
            (height = height_data->unk_0A, height <= target_height + 0x38) &&
            (height > target_height - 0x38) &&
            ((u32)(node->species - 0x33) >= 4U)) {
            actor->accuracy = 0x7C;
            actor->attack_bonus =
                ((s32)(actor->current_attack * 3) >> 1);
            prepare_directional_attack(actor, owner,
                          actor->facing, 1, 0);
        }
        node = NODE_BODY(((Rec_func_80174800_arg0 *)node)->unk_5C);
    }
}

/* Claims an action slot, starts the directional action animation, and advances status and turn counters. */
void begin_snowman_action_and_spend_turn(ActorRecord *action_state, ObjectPosition *effect_arg, SpriteFrameState *anim_state, ActorRecord *actor) {
    actor->movement_queue_state = actor->movement_queue_state & 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && ((try_claim_dungeon_action_slot(actor) << 0x10) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), effect_arg, 8, 0x300);
        if ((try_claim_dungeon_action_slot(actor) << 0x10) == 0) {
            action_state->action_id = 0x17;
            action_state->unk_8C.word = 0;
            action_state->action_phase = 0;
            anim_state->frameTable = (snowman_attack_direction_frames);
            select_sprite_entry(anim_state,
                          *((((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7)
                            + (u8 *)((s32 *)snowman_attack_direction_frames)),
                          0);
            advance_status_timers(actor);
            actor->pending_turn_updates = actor->pending_turn_updates - 1;
        }
    }
}

/* Prepares attacks near the tile ahead, resolves hits with particle bursts, then spends MP and ends the
 * action. */
void advance_directional_attack_sequence(ActorRecord *action, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    R10_80174898_OffsetTable direction_offsets = (*(R10_80174898_OffsetTable *)&D_80170854);
    s32 offset_coord;

    switch (action->action_phase) {
    case 0:
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        action->action_timer = 0x14;
        action->action_phase++;
        break;

    case 1:
        if (((--action->action_timer) == 0x11) ||
            (sprite->flags & 0x8000)) {
            R10_80174898_OffsetPair *direction_offset;
            u16 flags;
            s32 height;
            s32 target_x;
            s32 tile_x;
            s32 y_offset;
            s32 x_offset;

            flags = sprite->flags;
            sprite->flags = flags | 0x0800;
            height = position->z.w.i;
            tile_x = sprite->tile_x;
            direction_offset = &direction_offsets.entries[(entity->facing >> 9) & 7];
            x_offset = direction_offset->x;
            target_x = tile_x + x_offset;
            y_offset = direction_offset->y;
            offset_coord = sprite->tile_y + y_offset;
            target_x = target_x & 0xFFFF;
            prepare_directional_attacks_for_neighbor_entities(entity, target_x, offset_coord & 0xFFFF, height);
        }
        if ((action->action_timer == 0x0A) ||
            (sprite->flags & 0x8000)) {
            sprite->flags &= 0xF7FF;
            play_sound_if_enabled(0x606);
        }
        if ((action->action_timer == 9) ||
            (sprite->flags & 0x8000)) {
            R10_80174898_OffsetPair *direction_offset;
            u16 angle;
            s32 height;
            s32 tile_x;
            s32 x;
            s32 target_x;
            s32 y_offset;

            angle = entity->facing;
            direction_offset = direction_offsets.entries + ((angle >> 9) & 7);
            height = position->z.w.i;
            tile_x = sprite->tile_x;
            offset_coord = direction_offset->x;
            target_x = tile_x + offset_coord;
            y_offset = direction_offset->y;
            offset_coord = sprite->tile_y + y_offset;
            x = target_x & 0xFFFF;
            resolve_snowman_attack_at_tile(entity, x, offset_coord & 0xFFFF, height);
        }
        if ((action->action_timer <= 0) ||
            (sprite->flags & 0x8000)) {
            action->action_timer = 0;
            action->action_phase++;
        }
        break;

    case 2:
        if (sprite->flags & 0xE000) {
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            set_record_integer_tile_center(position,
                sprite->tile_x, sprite->tile_y);
            if (*(u8 **)&sprite->frameTable != snowman_direction_frames) {
                sprite->frameTable = snowman_direction_frames;
                sprite->flags &= 0xF7FF;
                select_sprite_entry(sprite,
                    (*(u8 **)&sprite->frameTable)[((g_game_work.view.camera_rotation.parts.viewAngle +
                        entity->facing + 0x100) >> 9) & 7],
                    0);
                action->action_phase++;
            }
        }
        break;

    case 3:
        spend_actor_mp(entity, 0x400);
        action->unk_8C.address = ((void *)update_snowman_behavior);
        g_dungeon_status.active_actor = 0;
        (entity->action_flags) &= 0x7FFF;
        break;
    }
}


/* Projects visible sprites in the linked effect chain using the shared depth adjustment. */
s32 project_snowman_sprite_chain(void *initial_payload, ObjectPosition *position, SpriteFrameState *entry, s32 unused)
{
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = ((s16 *)D_80175A18)[0];

        if (!(entry->flags & 0x80)) {
            project_sprite_commands(payload, position, entry, entry->depth_bias);
        }

        next_node = NODE_HEADER(payload)->chain_next;
        if (next_node == 0) {
            return 0;
        }
        payload = NODE_BODY(next_node);
        position = next_node->position;
        entry = next_node->sprite;
    }
}

/* Moves the effect along an oscillating path, changes its brightness, and expires it at frame 26. */
void update_effect_motion_and_brightness(RandomizedOscillatingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *render)
{
    R10_80174C70_LocalVector direction;
    R10_80174C70_LocalTable directions;
    SpriteFrameState *display = render;
    s32 render_step;
    s32 phase_angle;
    s32 phase_offset;
    u8 brightness;
    u32 frame;

    directions = (*(R10_80174C70_LocalTable *)&oscillating_effect_directions);

    frame = (u32)effect->age;
    switch (frame) {
    case 0:
    case 1:
    case 2:
    case 3:
        brightness = display->color.c.b + 0x18;
        display->color.c.b = brightness;
        display->color.c.g = brightness;
        display->color.c.r = brightness;

    case 4:
        effect->swing_radius = 0x20;
        display->angle_z = 0xA00;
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
        display->angle_z += 0x180;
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
        brightness = display->color.c.b - 0xE;
        display->color.c.b = brightness;
        display->color.c.g = brightness;
        display->color.c.r = brightness;
        effect->swing_radius = 0x18;
        display->angle_z += 0x30;
        break;

    case 26:
        (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    effect->age++;

    if (display->angle_z >= 0x1000) {
        display->angle_z -= 0x1000;
    }

    phase_angle = display->angle_z;
    phase_offset = phase_angle - 0x400;
    phase_angle = phase_offset;
    if ((s16)phase_offset < 0) {
        phase_angle = phase_offset + 0x1000;
    }
    {
        s16 normalized_phase = phase_angle;
        s32 sine = rcos(normalized_phase);
        s32 sine_radius = effect->swing_radius;
        s32 sine_product = sine_radius * sine;
        s32 cosine_angle = normalized_phase;

        render_step = sine_product << 4;
        phase_offset = rsin(cosine_angle);
    }

    {
        u8 *direction_ptr = (u8 *)&directions;
        s32 heading_x = effect->heading;
        s32 radius = effect->swing_radius;

        direction.x = (*(u16 *)(direction_ptr + (((heading_x - 0x400) >> 7) & 0x1C)));

        {
            s32 cosine_product = radius * phase_offset;
            s32 heading_y = effect->heading;

            direction_ptr += ((heading_y - 0x400) >> 7) & 0x1C;
            direction.y = (*(u16 *)(direction_ptr + (2)));

            {
                s32 height_step = cosine_product << 4;

                motion->z.v += height_step;
            }
        }
    }
    {
        s32 axis_step = direction.x;
        s32 axis_product = axis_step * render_step;

        axis_step = axis_product >> 4;
        motion->velocity_x.v = axis_step;
    }
    {
        s32 axis_step = direction.y;
        s32 axis_product = axis_step * render_step;

        motion->velocity_y.v = axis_product >> 4;
    }
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    return;
}

/* Spawns a small gray oscillating sprite near the source, oriented relative to the camera. */
void spawn_randomized_oscillating_effect(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *sprite, ActorRecord *actor)
{
    R10_80174F24_LocalVector direction;
    R10_80174F24_LocalTable directions;
    s16 angle;
    s32 jitter;
    s32 coordinate;
    s32 x_offset;
    R10_80174F24_S_func_80AF3724_2 *direction_entry;
    ObjectNodeHeader *object;
    RandomizedOscillatingEffectBody *state;
    ObjectPosition *transform;
    SpriteFrameState *display;

    directions = (*(R10_80174F24_LocalTable *)&oscillating_effect_directions);
    object = allocate_flagged_object_node(0x212);
    state = NODE_BODY(object);
    if (object != 0) {
        state->age = 0;
        angle = 0;
        do {
            if (((g_game_work.view.camera_rotation.parts.viewAngle + angle + 0x100) >> 9 & 7) == 2) {
                state->heading = angle;
            }
            angle += 0x200;
        } while (angle < 0x1000);

        object->update_callback = ((u8 *)update_effect_motion_and_brightness);
        register_node(object, project_sprite_chain);

        display = object->sprite;
        display->tpage_abr = 0x20;
        display->flags |= 0xC;

        transform = object->position;
        jitter = rand() & 0x1F;
        coordinate = origin->x.unsigned_parts.integer - 0x10;
        coordinate += jitter;
        transform->x.w.i = coordinate;
        jitter = rand() & 0x1F;
        coordinate = origin->y.unsigned_parts.integer - 0x10;
        coordinate += jitter;
        transform->y.w.i = coordinate;
        jitter = (rand() & 0x1F) - 0x70;
        coordinate = origin->z.unsigned_parts.integer;
        coordinate += jitter;
        transform->z.w.i = coordinate;

        direction_entry = (R10_80174F24_S_func_80AF3724_2 *)&directions;
        direction.x = ((R10_80174F24_S_func_80AF3724_2 *)((u8 *)direction_entry +
            (((state->heading - 0x400) >> 7) & 0x1C)))->unk_00;
        direction_entry = (R10_80174F24_S_func_80AF3724_2 *)((u8 *)direction_entry +
            (((state->heading - 0x400) >> 7) & 0x1C));
        direction.y = direction_entry->unk_02;
        x_offset = direction.x << 19;
        transform->velocity_x.v = x_offset;
        transform->velocity_y.v = direction.y << 19;
        transform->x.v += x_offset;
        transform->y.v += transform->velocity_y.v;

        display = object->sprite;
        display->scale_y = 0x200;
        display->scale_x = 0x200;
        display->color.c.b = 0x20;
        display->color.c.g = 0x20;
        display->color.c.r = 0x20;
        display->clut = 0x7DCF;
        display->flags |= 0x100;
        state->sprite_source = (*(R10_80174F24_LocalPacket *)snowman_particle_sprite_source);
        display->source = &state->sprite_source;
    }
}

/* Stops movement and waits for dungeon activity to finish, then clears the callback and counts the new
 * action. */
void wait_for_snowman_action_slot(ActorRecord *entity_data, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *other_data)
{
    ActorRecord *entity = entity_data;
    ActorRecord *other_entity = other_data;
    s32 kind = 0x18;

    other_entity->movement_queue_state &= 0x7F;
    entity->unk_8C.handler = wait_for_snowman_action_slot;
    entity->action_id = kind;
    entity->action_phase = 0;
    other_entity->pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & 0x2000) && ((has_pending_dungeon_activity(other_entity) << 16) == 0)) {
        entity->unk_8C.address = 0;
        entity->action_id = kind;
        entity->action_phase = 0;
        actor_action_reset_value = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* Advances the transition sprite, then restores the view tint to neutral and removes the effect. */
void restore_snowman_scene_tint(MonsterTintTransition *task, void *context, SpriteFrameState *input)
{
    s16 frames_left;
    GameWork *fade_state = &g_game_work;

    if (task->phase == 0) {
        (*(s32 *)snowman_transition_sprite_source) = *(s32 *)&input->source;
        advance_sprite_animation_and_textures(input);
        if (input->flags & 0xE000) {
            unlink_node(NODE_HEADER(task));
            task->ticks = 0x10;
            task->phase++;
            return;
        }
    } else {
        fade_state->view.tint.parts.tint_r = (u8)(fade_state->view.tint.parts.tint_r +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_r) / task->ticks));
        fade_state->view.tint.parts.tint_g = (u8)(fade_state->view.tint.parts.tint_g +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_g) / task->ticks));
        fade_state->view.tint.parts.tint_b = (u8)(fade_state->view.tint.parts.tint_b +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_b) / task->ticks));

        frames_left = task->ticks - 1;
        task->ticks = frames_left;
        if (frames_left <= 0) {
            NODE_HEADER(task)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}

/* Loads transition effects, fades the view tint, replaces the actor, and restores the new actor's facing. */
void advance_snowman_cd_image_sequence(ActorRecord *transition, ObjectPosition *position, SpriteFrameState *record, ActorRecord *actor) {
    void *object_data = ((&g_game_work));
    u8 state;
    u32 next_state;

    state = transition->action_phase;
    switch (state) {

    case 0:
        next_state = transition->action_phase + 1;
        transition->action_phase = next_state;
        return;

    case 1:
        run_cd_image_commands(snowman_image_commands, snowman_image_load_done, 0);
        transition->unk_AC.halves.low.s = 0;
        transition->action_phase++;
        actor->unk_8A = actor->facing;

    case 2:
    {
        s32 direction;
        u16 angle;

        direction = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7;
        angle = actor->facing;
        if (snowman_image_load_done[0] == 0 || direction != 2) {
            if (direction == 2) {
                return;
            }
            actor->facing = angle + 0x200;
            return;
        }
        run_cd_image_commands(snowman_image_commands, snowman_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, 0x04000AD4, 0x05000CC4);
        Control_CD(0x15, read_stream_cue_start_offset(), 0);
        (*snowman_effect_load_done) = 0;
        Control_CD(0xFF, ((s32 *)resource_completion_callback_address), snowman_effect_load_done);
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor), position, 8, 0x300);
        transition->action_timer = 0x10;
        transition->action_phase++;
    }

    case 3:
    {
        u16 old_timer = transition->action_timer;
        u16 timer = old_timer - 1;
        ActorEffectColor *target_color;

        transition->action_timer = timer;
        if ((s32)(timer << 16) <= 0) {
            u8 cd_finished = (*snowman_effect_load_done);
            transition->action_timer = old_timer;
            if (cd_finished == 0) {
                return;
            }
            transition->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }

        target_color = actor_effect_color_targets[lookup_masked_byte_table(actor)];
        ((R10_80175398_S_80175398_2 *)object_data)->unk_A8 +=
            (target_color->r - ((R10_80175398_S_80175398_2 *)object_data)->unk_A8) /
            transition->action_timer;
        ((R10_80175398_S_80175398_2 *)object_data)->unk_A9 +=
            (target_color->g - ((R10_80175398_S_80175398_2 *)object_data)->unk_A9) /
            transition->action_timer;
        ((R10_80175398_S_80175398_2 *)object_data)->unk_AA +=
            (target_color->b - ((R10_80175398_S_80175398_2 *)object_data)->unk_AA) /
            transition->action_timer;
        return;
    }

    case 4:
        object_data = allocate_flagged_object_node(0x12);
        if (object_data == NULL) {
            return;
        }
        {
            ObjectNodeHeader *effect = object_data;

            effect->update_callback = ((u8 *)restore_snowman_scene_tint);
            register_node(effect, ((u8 *)project_snowman_sprite_chain));
            /* BYTES: This action stores and reloads the tint-restoration effect node as one word. */
            *(ObjectNodeHeader **)&transition->unk_A8 = effect;
            effect->position->x.v = position->x.v;
            effect->position->y.v = position->y.v;
            (*(s16 *)D_80175A18) = -2;
            effect->position->z.v = position->z.v;
            object_data = effect->sprite;
            ((R10_80175398_DungeonTail *)object_data)->value1e = 0x1000;
            ((R10_80175398_DungeonTail *)object_data)->value1c = 0x1000;
            ((R10_80175398_DungeonTail *)object_data)->color = 0x00808080;
        }
        {
            s16 resource_index = lookup_masked_byte_table(actor) - 1;

            if (resource_index < 0) {
                s32 random_value = rand();

                resource_index = random_value % 3;
            }
            select_record_entry_and_value(object_data, dungeon_resource_buffer + ((s32 *)snowman_cd_effect_resource_offsets)[resource_index], 0);
        }
        record->flags |= 0x80;
        transition->action_timer = 0;
        next_state = transition->action_phase + 1;
        transition->action_phase = next_state;
        return;

    case 5:
    {
        u16 old_timer = transition->action_timer;
        transition->action_timer = old_timer + 1;
        if ((s16)old_timer < 30) {
            s16 update_count = 0;
            do {
                spawn_randomized_oscillating_effect(transition, position, record, actor);
                update_count++;
            } while (update_count < 8);
        }
    }
        /* BYTES: This action stores and reloads the tint-restoration effect node as one word. */
        object_data = *(ObjectNodeHeader **)&transition->unk_A8;
        object_data = ((R10_80175398_S_80175398_2 *)object_data)->unk_0C;
        if (((R10_80175398_S_80175398_2 *)object_data)->unk_14 & 0xE000) {
            transition->action_phase++;
        }

    case 6:
        if (transition->action_phase != 6) {
            return;
        }
        if (create_status_linked_render_effect(position, (*(void **)snowman_transition_sprite_source), (*(s16 *)D_80175A18), &staged_spawn_count) == 0) {
            return;
        }
        transition->action_timer = 0x10;
        transition->action_phase++;
        decrement_monster_entry_count(actor->species, 3);
        update_map_cell_flags_with_item_limit(record->tile_x, record->tile_y, 0x300);
        unlink_entity_node((struct EntityLinkNode *)actor);
        object_data = NODE_HEADER(actor);
        ((R10_80175398_S_80175398_2 *)object_data)->unk_10 |= 0x80000000;
        return;

    case 7:
    {
        u8 *linked_actor = advance_staged_entity_load(record, actor);
        actor->target = linked_actor;
        if (linked_actor == NULL) {
            return;
        }
        transition->action_timer = 0x10;
        transition->action_phase++;
        ((R10_80175398_S_80175398_7 *)(actor->target))->unk_2A = actor->facing;
        {
            u8 *linked_state = actor->target;
            s32 direction;
            u8 *direction_frames;

            object_data = ((R10_80175398_S_80175398_5_pre *)linked_state)[-1].unk_00;
            direction = ((g_game_work.view.camera_rotation.parts.viewAngle + ((R10_80175398_S_80175398_5 *)linked_state)->unk_2A + 0x100) >> 9) & 7;
            direction_frames = ((R10_80175398_S_80175398_2 *)object_data)->unk_2C;
            select_indirect_table_entry(object_data, direction_frames[direction], ((R10_80175398_S_80175398_2 *)object_data)->unk_04);
        }
        ((R10_80175398_S_80175398_2 *)object_data)->unk_14 &= 0xFFFE;
    }

    case 8:
    {
        u16 timer = transition->action_timer - 1;
        transition->action_timer = timer;
        if ((s32)(timer << 16) > 0) {
            return;
        }
        {

            ((R10_80175398_S_80175398_7 *)(actor->target))->unk_2A = actor->unk_8A;
            NODE_HEADER(transition)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
    }
        actor->pending_turn_updates = 0;

        return;
    default:
        return;
    }
}

/* Runs resolve_actor_floor_trap_once and installs update_snowman_behavior when it returns positive. */
void resolve_snowman_floor_trap(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(state, motion, position, actor) > 0) {
        state->unk_8C.handler = update_snowman_behavior;
    }
}

/* Runs propagate_actor_action_flag and installs update_snowman_behavior when it returns nonzero. */
void propagate_snowman_action_flag(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor) {
    if (propagate_actor_action_flag(state, motion, position, actor)) {
        state->unk_8C.handler = update_snowman_behavior;
    }
}
