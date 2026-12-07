/* Projected effect quads, linked trails, particle animation, and a timed attack sequence. */
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle/draw_linked_effect_chain.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"

/* Transforms four colored vertices and queues a visible shaded quad with the requested depth bias. */
void project_vertex_shaded_effect_quad(EntityEffectSequencePrefix *quad, ObjectPosition *position, SpriteFrameState *render_state, s16 depth_bias)
{
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    POLY_G4 *packet;
    u8 *texture;
    s32 ot_index;
    u16 render_flags;
    u8 texture_flags;
    GameWork *render_state_ptr = &g_game_work;
    MATRIX base_matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_state->flags |= 0x8000;

    PushMatrix();

    scratch->scale.vz = 0x2000;
    scratch->scale.vy = 0x2000;
    scratch->scale.vx = 0x2000;
    scratch->angles.vx = render_state->angle_x;
    scratch->angles.vz = render_state->angle_z;
    scratch->angles.vy = render_state->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&base_matrix);
    CompMatrix(&base_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = render_state->source;
    scratch->render_flags = render_state->flags;

    mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = mode + 1;
    SetDrawMode(mode, 0, 1, GetTPage(0, 0, 0, 0) & 0xFFFF, 0);
    mode->tag = (mode->tag & 0xFF000000) |
        (g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] & 0x00FFFFFF);
    g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] =
        (g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] & 0xFF000000) |
        ((u32)mode & 0x00FFFFFF);

    {
        GpuContext *render_context;

        render_context = g_game_work.draw_buffer;
        packet = render_context->packetCursor;
        render_context->packetCursor = packet + 1;
    }

    scratch->vertices[0].vx = quad->path[0];
    scratch->vertices[1].vx = quad->path[3];
    scratch->vertices[2].vx = quad->path[6];
    scratch->vertices[3].vx = quad->path[9];
    scratch->vertices[0].vy = quad->path[1];
    scratch->vertices[1].vy = quad->path[4];
    scratch->vertices[2].vy = quad->path[7];
    scratch->vertices[3].vy = quad->path[10];
    scratch->vertices[0].vz = quad->path[2];
    scratch->vertices[1].vz = quad->path[5];
    scratch->vertices[2].vz = quad->path[8];
    scratch->vertices[3].vz = quad->path[11];

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                             &scratch->vertices[2], &scratch->vertices[3],
                             (s32 *)&packet->x0, (s32 *)&packet->x1,
                             (s32 *)&packet->x2, (s32 *)&packet->x3,
                             &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < 0x1E0) {
        if ((((u16)(packet->x0 + 0x20) < 0x181) &&
             ((u16)(packet->y0 + 0x20) < 0x121)) |
            (((u16)(packet->x1 + 0x20) < 0x181) &&
             ((u16)(packet->y1 + 0x20) < 0x121)) |
            (((u16)(packet->x2 + 0x20) < 0x181) &&
             ((u16)(packet->y2 + 0x20) < 0x121)) |
            (((u16)(packet->x3 + 0x20) < 0x181) &&
             ((u16)(packet->y3 + 0x20) < 0x121))) {
            render_state->flags &= 0x7FFF;
            texture_flags = texture[1];
            render_state->color.c.code = texture_flags;
            render_flags = scratch->render_flags;
            if (render_flags & 8) {
                render_state->color.c.code = (render_flags & 4) ?
                    (texture_flags | 2) : (texture_flags & 0xFD);
            }

            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red0 = quad->colors[0].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red1 = quad->colors[1].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red2 = quad->colors[2].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red3 = quad->colors[3].word;
            ((GpuLinkTag *)&packet->tag)->len = 8;
            packet->code = 0x3A;

            packet->tag = (packet->tag & 0xFF000000) |
                (scratch->ordering_table[scratch->ot_index] & 0x00FFFFFF);
            scratch->ordering_table[scratch->ot_index] =
                (scratch->ordering_table[scratch->ot_index] & 0xFF000000) |
                ((u32)packet & 0x00FFFFFF);

            mode = render_state_ptr->draw_buffer->packetCursor;
            render_state_ptr->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 1, GetTPage(0, 1, 0, 0) & 0xFFFF, 0);
            mode->tag = (mode->tag & 0xFF000000) |
                (scratch->ordering_table[scratch->ot_index] & 0x00FFFFFF);
            scratch->ordering_table[scratch->ot_index] =
                (scratch->ordering_table[scratch->ot_index] & 0xFF000000) |
                ((u32)mode & 0x00FFFFFF);
        }
    }

    PopMatrix();
}

/* Draws a shaded quad for each node in the linked effect chain using that node's position and appearance. */
s32 draw_linked_effect_chain(EntityEffectSequencePrefix *state, ObjectPosition *position, SpriteFrameState *appearance) {
    ObjectNodeHeader *node;
    for (;;) {
        project_vertex_shaded_effect_quad(state, position, appearance, 0);
        node = NODE_HEADER(state)->chain_next;
        state = NODE_BODY(node);
        if (node == 0) break;
        position = node->position;
        appearance = node->sprite;
    }
    return 0;
}

/* Changes paired byte fields at selected countdown stages and marks the effect for removal when the
   counter ends. */
void update_effect_countdown_fields(EntityEffectSequenceBody *object)
{
    s32 phase_index;
    s32 pair_offset;

    phase_index = (s16)(object->prefix.timer3A - 3);
    linked_effect_update_flag[0] = 1;
    switch (phase_index) {
    case 3:
    case 7:
        object->sprite_source[0].command.data.texture.u0 -= 0x60;
        object->sprite_source[1].command.data.texture.u0 -= 0x60;
        object->sprite_source[0].command.data.texture.v0 += 0x20;
        object->sprite_source[1].command.data.texture.v0 += 0x20;
        break;
    case 4:
    case 6:
    case 8:
    case 9:
        object->sprite_source[0].command.data.texture.u0 += 0x20;
        object->sprite_source[1].command.data.texture.u0 += 0x20;
        object->sprite_source[0].command.offset_x -= 1;
        object->sprite_source[1].command.offset_x += 1;
        break;
    case 2:
        object->sprite_source[0].command.data.texture.height = 24;
        do {
            object->sprite_source[1].command.data.texture.height = 24;
        } while (0);
        pair_offset = -12;
        object->sprite_source[0].command.offset_y = pair_offset;
        object->sprite_source[1].command.offset_y = pair_offset;
        object->sprite_source[0].command.data.texture.u0 += 0x20;
        object->sprite_source[1].command.data.texture.u0 += 0x20;
        break;
    case 0:
        object->sprite_source[0].command.data.texture.height = 16;
        do {
            object->sprite_source[1].command.data.texture.height = 16;
        } while (0);
        pair_offset = -8;
        object->sprite_source[0].command.offset_y = pair_offset;
        object->sprite_source[1].command.offset_y = pair_offset;
    case 1:
    case 5:
    case 10:
        object->sprite_source[0].command.data.texture.u0 += 0x20;
        object->sprite_source[1].command.data.texture.u0 += 0x20;
        break;
    }
    {
        s16 remaining_steps = object->prefix.timer3A - 1;
        object->prefix.timer3A = remaining_steps;
        if (remaining_steps <= 0) {
            NODE_HEADER(object)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
/* Eight direction pairs; scale-one motion and scale-five spawn offsets. */
const Row_819A1450_LocalTable rotating_sprite_direction_steps = {{{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, 65535}, {0, 65535}, {1, 65535}}};
const Row_819A1654_PointTable linked_effect_octant_offsets[1] = {{{{5, 0}, {5, 5}, {0, 5}, {-5, 5}, {-5, 0}, {-5, 65531}, {0, 65531}, {5, 65531}}}};

/* Moves and animates a sprite while fading its grayscale color in proportion to its remaining lifetime. */
void fade_moving_effect(RotatingDirectionalSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *primitive)
{
    s32 brightness;
    s32 x;
    s32 y;
    s32 dx;
    s32 dy;
    u16 ticks_left;

    ticks_left = effect->ticks_left;
    linked_effect_update_flag[0] = 1;
    effect->ticks_left = ticks_left - 1;
    advance_sprite_animation_and_textures(primitive);
    brightness = (effect->ticks_left << 7) /
            effect->duration;
    primitive->color.c.b = brightness;
    primitive->color.c.g = brightness;
    primitive->color.c.r = brightness;
    x = motion->x.v;
    dx = motion->velocity_x.v;
    y = motion->y.v;
    dy = motion->velocity_y.v;
    motion->x.v = x + dx;
    motion->y.v = y + dy;
    if (effect->ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= 0x8000;
    }
}

/* Fades the sprite's grayscale color in proportion to its remaining lifetime and removes it at zero. */
void fade_gray_sprite_by_remaining_life(Row_819A0FC0_S_func_819A0FC0_0 *fadeState, void *unused, Row_819A0FC0_S_func_819A0FC0_1 *primitive)
{
    s32 brightness;
    u16 remainingTicks;

    remainingTicks = fadeState->unk_3A - 1;
    brightness = (s32)((s32)(remainingTicks << 0x10) >> 9) /
                 (s16)fadeState->unk_3C;
    linked_effect_update_flag[0] = 1;
    fadeState->unk_3A = remainingTicks;
    primitive->unk_0E = (s8)brightness;
    primitive->unk_0D = (s8)brightness;
    primitive->unk_0C = (s8)brightness;
    if ((s16)fadeState->unk_3A <= 0) {
        *(u16 *)((u8 *)fadeState - 2) =
            (u16)(((Row_819A0FC0_S_func_819A0FC0_2 *)((u8 *)fadeState - 2))->unk_00 | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Scales four saved vertex colors by the remaining lifetime and removes the effect when the countdown
   ends. */
void fade_quad_vertex_colors(EntityEffectSequencePrefix *fade)
{
    s32 color_index;
    s16 ticks_left;

    ticks_left = fade->timer3A;
    linked_effect_update_flag[0] = 1;
    ticks_left--;
    fade->timer3A = ticks_left;
    for (color_index = 0; color_index < 4; color_index++) {
        fade->colors[color_index].c.r =
            fade->initial_colors[color_index].c.r * fade->timer3A /
            fade->timer3C;
        fade->colors[color_index].c.g =
            fade->initial_colors[color_index].c.g * fade->timer3A /
            fade->timer3C;
        fade->colors[color_index].c.b =
            fade->initial_colors[color_index].c.b * fade->timer3A /
            fade->timer3C;
    }
    if (fade->timer3A <= 0) {
        NODE_HEADER(fade)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Interpolates six saved geometry values and fades four vertex colors over the effect's countdown. */
void interpolate_quad_geometry_and_fade_colors(EntityEffectSequencePrefix *effect) {
    s32 blend_ticks;
    s32 elapsed_ticks;
    s32 color_index;
    s16 ticks_left;

    ticks_left = effect->timer3A - 1;
    linked_effect_update_flag[0] = 1;
    blend_ticks = effect->mode3E;
    effect->timer3A = ticks_left;
    elapsed_ticks = effect->timer3C - ticks_left;
    if (blend_ticks >= elapsed_ticks) {
        effect->path[0] = (s16) (effect->path[6]
            + ((s32) (effect->path[12] * elapsed_ticks) / blend_ticks));
        effect->path[1] = (s16) (effect->path[7]
            + ((s32) (effect->path[13] * (effect->timer3C
            - effect->timer3A)) / effect->mode3E));
        effect->path[2] = (s16) (effect->path[8]
            + ((s32) (effect->path[14] * (effect->timer3C
            - effect->timer3A)) / effect->mode3E));
        effect->path[3] = (s16) (effect->path[9]
            + ((s32) (effect->path[15] * (effect->timer3C
            - effect->timer3A)) / effect->mode3E));
        effect->path[4] = (s16) (effect->path[10]
            + ((s32) (effect->path[16] * (effect->timer3C
            - effect->timer3A)) / effect->mode3E));
        effect->path[5] = (s16) (effect->path[11]
            + ((s32) (effect->path[17] * (effect->timer3C
            - effect->timer3A)) / effect->mode3E));
    }
    for (color_index = 0; color_index < 4; color_index++) {
        effect->colors[color_index].c.r =
            ((s32) (effect->initial_colors[color_index].c.r * effect->timer3A) / effect->timer3C);
        effect->colors[color_index].c.g =
            ((s32) (effect->initial_colors[color_index].c.g * effect->timer3A) / effect->timer3C);
        effect->colors[color_index].c.b =
            ((s32) (effect->initial_colors[color_index].c.b * effect->timer3A) / effect->timer3C);
    }
    if (effect->timer3A <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Fades and rotates a sprite while decrementing an extra byte field, then removes it when its
   countdown ends. */
void fade_and_rotate_effect_sprite(EntityEffectSequenceBody *effect, s32 unused, SpriteFrameState *primitive)
{
    EntityEffectSequenceBody *state = effect;
    s32 intensity;
    u16 ticks_left;

    ticks_left = state->prefix.timer3A - 1;
    intensity = ((s32)(ticks_left << 16) >> 9) / state->prefix.timer3C;
    linked_effect_update_flag[0] = 1;
    state->prefix.timer3A = ticks_left;
    primitive->color.c.b = intensity;
    primitive->color.c.g = intensity;
    primitive->color.c.r = intensity;
    state->sprite_source[0].command.offset_x -= 1;
    primitive->angle_z += state->prefix.random40;
    if (state->prefix.timer3A <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Rotates the sprite and fades its grayscale color in proportion to the countdown, then removes it. */
void rotate_and_fade_timed_sprite(EntityEffectSequencePrefix *work, ObjectPosition *unused, SpriteFrameState *obj) {
    s32 scaled_count;
    u16 count;
    u16 angle;

    count = work->timer3A - 1;
    scaled_count = (s32)((s32)(count << 16) >> 9) / work->timer3C;
    work->timer3A = count;
    angle = obj->angle_z;
    linked_effect_update_flag[0] = 1;
    obj->angle_z = angle + 0x190;
    obj->color.c.b = scaled_count;
    obj->color.c.g = scaled_count;
    obj->color.c.r = scaled_count;
    if (work->timer3A > 0) {
        return;
    }
    NODE_HEADER(work)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

/* Creates a randomly rotated gray sprite at an actor-relative offset with velocity from its direction
   table. */
void create_rotating_directional_sprite(Row_819A1450_S_819A1450_4 *source, ObjectPosition *unused_1, SpriteFrameState *unused_2, s16 offset_x, s16 offset_y,
                   s16 offset_z)
{
    Row_819A1450_LocalTable direction_table;
    ObjectNodeHeader *node;
    SpriteFrameState *part;
    ObjectPosition *coords;
    RotatingDirectionalSpriteBody *setup;
    s16 direction;

    direction_table = rotating_sprite_direction_steps;
    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        setup = NODE_BODY(node);
        setup->ticks_left = 5;
        setup->duration = 5;
        node->update_callback = D_800246F0;
        register_node(node, project_sprite_chain);

        part = node->sprite;
        part->tpage_abr = 0x20;
        part->flags |= 0xC;
        part->angle_z = (rand() & 7) << 9;
        part->depth_bias = 0;

        coords = node->position;
        coords->x.w.i = offset_x;
        coords->y.w.i = offset_y;
        coords->z.w.i = offset_z;
        coords->x.w.i += source->unk_84;
        coords->y.w.i += source->unk_86;
        coords->z.w.i += source->unk_88;

        direction = source->unk_36;
        coords->velocity_x.v =
            (s32)direction_table.entries[direction].first << 20;
        direction = source->unk_36;
        coords->velocity_y.v =
            (s32)direction_table.entries[direction].second << 20;

        part = node->sprite;
        part->scale_y = 0x800;
        part->scale_x = 0x800;
        part->color.c.b = 0x80;
        part->color.c.g = 0x80;
        part->color.c.r = 0x80;
        select_record_entry_and_value(part, directional_sprite_entries, 0);
    }
}

/* Runs a timed attack visual sequence with particle bursts, linked trails, sound, and completion cleanup. */
void advance_entity_effect_sequence(Row_819A1654_Entity *entity, ObjectPosition *saved_context, SpriteFrameState *saved_data) {
    Row_819A1654_PointTable points;
    ObjectNodeHeader *task;
    EntityEffectSequenceBody *task_body;
    EntityEffectSequencePrefix *effect;
    SpriteFrameState *sprite;
    ObjectPosition *coord;
    ObjectPosition *start_origin;
    ObjectPosition *origin_loop;
    ObjectPosition *origin_second;
    ObjectPosition *origin_path;
    Row_819A1654_Blob24 *copy_page;
    ActorRecord *world;
    ActorRecord *focus;
    ObjectPosition *focus_coord;
    s32 spawn_index;
    s32 path_pair;
    s32 first_path_timer;
    s32 sound_id;
    s32 saved_timer;
    s16 rechecked_timer;
    ActorRecord *start_world;
    Row_819A1654_World *hit_world;
    void (*particle_callback)(EntityEffectSequenceBody *, s32, SpriteFrameState *);

    *&points = *(Row_819A1654_PointTable *)&linked_effect_octant_offsets;

    entity->age++;

    {
        s32 dispatch_state;
        s32 interp_work;
        dispatch_state = entity->state;
        switch (dispatch_state) {
        case 0:
        start_world = primary_actor_record;
        ((PlayerRecord *)start_world)->trail_sprite_source = 0;
        start_world->action_timer = 20;
        linked_effect_chain_count[0] = 6;
        entity->state++;
        start_origin = &view_reference_entity;
        {
            Row_819A1654_Blob24 *flag_base = linked_effect_target_sprite_commands;
            entity->base[0] = start_origin->x.w.i;
            entity->base[1] = start_origin->y.w.i;
            entity->base[2] = start_origin->z.w.i;
            /* The update flag follows the pair of 12-byte sprite sources. */
            *(s16 *)(flag_base + 1) = 1;
        }
    case 1:
        if ((*entity->header & 0x80) != 0) {
            u8 *hit_world_page = (u8 *)0x80080000;
            s16 next_state;
            u16 angle;
            hit_world = *(Row_819A1654_World **)(hit_world_page + 0x14A8);
            entity->timer = 33;
            hit_world->fieldA6--;
            hit_world->fieldA8 = entity->type;
            next_state = entity->state;
            angle = (*(Row_819A1654_World **)(hit_world_page + 0x14A8))->angle;
            entity->state = next_state + 1;
            entity->age = 0;
            entity->point_index = (angle >> 9) & 7;
            break;
        }
        break;

        case 2:
            entity->timer--;
            if (entity->timer <= 0) {
                entity->timer = 16;
                entity->state++;
                break;
            }

            if (entity->timer == 18) {
                spawn_index = read_sound_mode_blocking_status(4);
                sound_id = 0x4300;
                if (spawn_index != 2) {
                    sound_id = 0x300;
                }
                play_sound_if_enabled(sound_id);
            }

            if (entity->timer == 24) {
                if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, &entity->x, 0) != 0) {
                    spawn_index = 0;
                    particle_callback = fade_and_rotate_effect_sprite;
                    origin_loop = &view_reference_entity;
                    do {
                        task = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
                        task_body = NODE_BODY(task);
                        effect = &task_body->prefix;
                        if (task != 0) {
                            effect->timer3A = 20;
                            effect->timer3C = 20;
                            effect->random40 = (func_80069EF8() & 0xFF) + 200;
                            task->update_callback = particle_callback;
                            register_node(task, project_sprite_chain);
                            sprite = task->sprite;
                            sprite->tpage_abr = 32;
                            sprite->flags |= 0xC;
                            coord = task->position;
                            coord->x.w.i = entity->x + origin_loop->x.w.i;
                            coord->y.w.i = entity->y + origin_loop->y.w.i;
                            coord->z.w.i = entity->z + origin_loop->z.w.i;
                            sprite = task->sprite;
                            interp_work = 0x1000;
                            sprite->scale_y = interp_work;
                            sprite->scale_x = interp_work;
                            interp_work = 0x80;
                            sprite->color.c.b = interp_work;
                            sprite->color.c.g = interp_work;
                            sprite->color.c.r = interp_work;
                            sprite->angle_x = (func_80069EF8() & 0xF) << 8;
                            sprite->angle_y = (func_80069EF8() & 0xF) << 8;
                            sprite->angle_z = (func_80069EF8() & 0xF) << 8;
                            task_body->sprite_source[0] = linked_effect_rotating_particle_command[0];
                            sprite->source = task_body->sprite_source;
                        }
                        spawn_index++;
                    } while (spawn_index < 10);
                }
            }

            if (entity->timer == 24) {
                if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, &entity->x, 0) != 0) {
                    task = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
                    task_body = NODE_BODY(task);
                    effect = &task_body->prefix;
                    if (task != 0) {
                        s32 burst_size;
                        u16 burst_flags;
                        effect->timer3A = 20;
                        effect->timer3C = 20;
                        task->update_callback = rotate_and_fade_timed_sprite;
                        register_node(task, project_sprite_chain);
                        burst_size = 96;
                        sprite = task->sprite;
                        burst_flags = sprite->flags;
                        origin_second = &view_reference_entity;
                        sprite->tpage_abr = burst_size;
                        sprite->flags = burst_flags | 0xC;
                        coord = task->position;
                        coord->x.w.i = entity->x + origin_second->x.w.i;
                        coord->y.w.i = entity->y + origin_second->y.w.i;
                        coord->z.w.i = entity->z + origin_second->z.w.i;
                        sprite = task->sprite;
                        sprite->scale_y = 0x1000;
                        sprite->scale_x = 0x1000;
                        sprite->color.c.b = 0x80;
                        sprite->color.c.g = 0x80;
                        sprite->color.c.r = 0x80;
                        task_body->sprite_source[0] = linked_effect_task_values[0];
                        (sprite->source) = task_body->sprite_source;
                    }
                }
            }

            if (entity->timer < 10) {
                if (entity->timer < 6) {
                    if (entity->timer != 3) {
                        s32 second_path_timer;
                        path_pair = entity->timer == 4;
                        second_path_timer = 2;
                        first_path_timer = 4;
                        if (entity->timer == second_path_timer) {
                            path_pair = second_path_timer;
                        }
                        if (entity->timer == 1) {
                            path_pair = 3;
                        }

                        if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, &entity->x, 0) != 0) {
                            s32 path_point;
                            Row_819A1654_Entity *path_entity;
                            Row_819A1654_Entity *next_entity;
                            s32 path_half;
                            u32 dim_color;
                            path_point = path_pair * 2;
                            path_entity = (Row_819A1654_Entity *)((u8 *)entity + (path_point + path_pair) * 4);
                            path_point++;
                            path_half = entity->x / 2;
                            origin_path = &view_reference_entity;
                            path_entity->path[0] = path_half + (origin_path->x.w.i - entity->base[0]) / 2;
                            path_entity->path[1] = entity->y / 2 + (origin_path->y.w.i - entity->base[1]) / 2;
                            path_entity->path[2] = entity->z / 2 + (origin_path->z.w.i - entity->base[2]) / 2;
                            next_entity = (Row_819A1654_Entity *)((u8 *)entity + path_point * 3 * 2);
                            next_entity->path[0] = entity->x / 4 + (origin_path->x.w.i - entity->base[0]) / 2;
                            next_entity->path[1] = entity->y / 4 + (origin_path->y.w.i - entity->base[1]) / 2;
                            next_entity->path[2] = entity->z / 4 + (origin_path->z.w.i - entity->base[2]) / 2;

                            if (entity->timer == first_path_timer) {
                                task = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
                                task_body = NODE_BODY(task);
                                effect = &task_body->prefix;
                                if (task != 0) {
                                    effect->timer3A = 20;
                                    effect->timer3C = 20;
                                    task->update_callback = fade_quad_vertex_colors;
                                    register_node(task, draw_linked_effect_chain);
                                    sprite = task->sprite;
                                    sprite->tpage_abr = 32;
                                    sprite->flags |= 0xC;
                                    effect->path[0] = entity->path[6];
                                    effect->path[1] = entity->path[7];
                                    effect->path[2] = entity->path[8];
                                    effect->path[3] = entity->path[0];
                                    effect->path[4] = entity->path[1];
                                    effect->path[5] = entity->path[2];
                                    effect->path[6] = entity->path[9];
                                    effect->path[7] = entity->path[10];
                                    effect->path[8] = entity->path[11];
                                    effect->path[9] = entity->path[3];
                                    effect->path[10] = entity->path[4];
                                    effect->path[11] = entity->path[5];
                                    coord = task->position;
                                    coord->x.w.i = entity->base[0];
                                    coord->y.w.i = entity->base[1];
                                    coord->z.w.i = entity->base[2];
                                    sprite = task->sprite;
                                    sprite->scale_y = 0x1000;
                                    sprite->scale_x = 0x1000;
                                    sprite->color.c.b = 0x80;
                                    sprite->color.c.g = 0x80;
                                    sprite->color.c.r = 0x80;
                                    task_body->sprite_source[0] = linked_effect_task_values[0];
                                    (sprite->source) = task_body->sprite_source;
                                }
                            }

                            if (entity->timer == 2) {
                                task = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
                                task_body = NODE_BODY(task);
                                effect = &task_body->prefix;
                                if (task != 0) {
                                    s32 bright_color;
                                    bright_color = 0x804020;
                                    dim_color = 0x201008;
                                    effect->initial_colors[0].word = bright_color;
                                    effect->initial_colors[2].word = dim_color;
                                    effect->initial_colors[3].word = dim_color;
                                    effect->initial_colors[1].word = bright_color;
                                    effect->colors[0].word = effect->initial_colors[0].word;
                                    effect->colors[1].word = effect->initial_colors[1].word;
                                    effect->colors[2].word = effect->initial_colors[2].word;
                                    effect->colors[3].word = effect->initial_colors[3].word;
                                    effect->timer3A = 20;
                                    effect->timer3C = 20;
                                    task->update_callback = fade_quad_vertex_colors;
                                    register_node(task, draw_linked_effect_chain);
                                    sprite = task->sprite;
                                    sprite->tpage_abr = 32;
                                    sprite->flags |= 0xC;
                                    effect->path[0] = entity->path[12];
                                    effect->path[1] = entity->path[13];
                                    effect->path[2] = entity->path[14];
                                    effect->path[3] = entity->path[6];
                                    effect->path[4] = entity->path[7];
                                    effect->path[5] = entity->path[8];
                                    effect->path[6] = entity->path[15];
                                    effect->path[7] = entity->path[16];
                                    effect->path[8] = entity->path[17];
                                    effect->path[9] = entity->path[9];
                                    effect->path[10] = entity->path[10];
                                    effect->path[11] = entity->path[11];
                                    coord = task->position;
                                    coord->x.w.i = entity->base[0];
                                    coord->y.w.i = entity->base[1];
                                    coord->z.w.i = entity->base[2];
                                    sprite = task->sprite;
                                    sprite->scale_y = 0x1000;
                                    sprite->scale_x = 0x1000;
                                    sprite->color.c.b = 0x80;
                                    sprite->color.c.g = 0x80;
                                    sprite->color.c.r = 0x80;
                                    task_body->sprite_source[0] = linked_effect_task_values[0];
                                    (sprite->source) = task_body->sprite_source;
                                }
                            }

                            saved_timer = entity->timer;
                            if (saved_timer == 1) {
                                task = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
                                task_body = NODE_BODY(task);
                                effect = &task_body->prefix;
                                if (task != 0) {
                                    s32 bright_color;
                                    bright_color = 0x804020;
                                    dim_color = 0x201008;
                                    effect->initial_colors[0].word = bright_color;
                                    effect->initial_colors[2].word = dim_color;
                                    effect->initial_colors[3].word = dim_color;
                                    effect->initial_colors[1].word = bright_color;
                                    effect->colors[0].word = effect->initial_colors[0].word;
                                    effect->colors[1].word = effect->initial_colors[1].word;
                                    effect->colors[2].word = effect->initial_colors[2].word;
                                    effect->colors[3].word = effect->initial_colors[3].word;
                                    effect->timer3A = 20;
                                    effect->timer3C = 20;
                                    task->update_callback = fade_quad_vertex_colors;
                                    register_node(task, draw_linked_effect_chain);
                                    sprite = task->sprite;
                                    sprite->tpage_abr = 32;
                                    sprite->flags |= 0xC;
                                    effect->path[0] = entity->path[18];
                                    effect->path[1] = entity->path[19];
                                    effect->path[2] = entity->path[20];
                                    effect->path[3] = entity->path[12];
                                    effect->path[4] = entity->path[13];
                                    effect->path[5] = entity->path[14];
                                    effect->path[6] = entity->path[21];
                                    effect->path[7] = entity->path[22];
                                    effect->path[8] = entity->path[23];
                                    effect->path[9] = entity->path[15];
                                    effect->path[10] = entity->path[16];
                                    effect->path[11] = entity->path[17];
                                    coord = task->position;
                                    coord->x.w.i = entity->base[0];
                                    coord->y.w.i = entity->base[1];
                                    coord->z.w.i = entity->base[2];
                                    sprite = task->sprite;
                                    sprite->scale_y = 0x1000;
                                    sprite->scale_x = 0x1000;
                                    sprite->color.c.b = 0x80;
                                    sprite->color.c.g = 0x80;
                                    sprite->color.c.r = 0x80;
                                    task_body->sprite_source[0] = linked_effect_task_values[0];
                                    (sprite->source) = task_body->sprite_source;
                                }

                                rechecked_timer = entity->timer;
                                if (rechecked_timer == saved_timer) {
                                    task = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
                                    task_body = NODE_BODY(task);
                                    effect = &task_body->prefix;
                                    if (task != 0) {
                                        effect->timer3A = 20;
                                        effect->timer3C = 20;
                                        effect->initial_colors[0].word = 0x10000;
                                        effect->initial_colors[2].word = 0x804020;
                                        effect->initial_colors[3].word = 0x804020;
                                        effect->initial_colors[1].word = 0x10000;
                                        effect->mode3E = 2;
                                        effect->colors[0].word = effect->initial_colors[0].word;
                                        effect->colors[1].word = effect->initial_colors[1].word;
                                        effect->colors[2].word = effect->initial_colors[2].word;
                                        effect->colors[3].word = effect->initial_colors[3].word;
                                        task->update_callback = interpolate_quad_geometry_and_fade_colors;
                                        register_node(task, draw_linked_effect_chain);
                                        sprite = task->sprite;
                                        sprite->tpage_abr = 32;
                                        sprite->flags |= 0xC;
                                        effect->path[0] = entity->path[12];
                                        effect->path[1] = entity->path[13];
                                        effect->path[2] = entity->path[14];
                                        effect->path[3] = entity->path[6];
                                        effect->path[4] = entity->path[7];
                                        effect->path[5] = entity->path[8];
                                        effect->path[6] = entity->path[12];
                                        effect->path[7] = entity->path[13];
                                        effect->path[8] = entity->path[14];
                                        effect->path[9] = entity->path[6];
                                        effect->path[10] = entity->path[7];
                                        effect->path[11] = entity->path[8];
                                        effect->path[12] = points.point[entity->point_index].x * 8;
                                        effect->path[13] = points.point[entity->point_index].y * 8;
                                        effect->path[14] = 0;
                                        effect->path[15] = points.point[entity->point_index].x * 8;
                                        effect->path[16] = points.point[entity->point_index].y * 8;
                                        effect->path[17] = 0;
                                        coord = task->position;
                                        coord->x.w.i = entity->base[0];
                                        coord->y.w.i = entity->base[1];
                                        coord->z.w.i = entity->base[2];
                                        sprite = task->sprite;
                                        sprite->scale_y = 0x1000;
                                        sprite->scale_x = 0x1000;
                                        sprite->color.c.b = 0x80;
                                        sprite->color.c.g = 0x80;
                                        sprite->color.c.r = 0x80;
                                        task_body->sprite_source[0] = linked_effect_task_values[0];
                                        (sprite->source) = task_body->sprite_source;
                                    }

                                    saved_timer = entity->timer;
                                    if (saved_timer == rechecked_timer) {
                                        task = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
                                        task_body = NODE_BODY(task);
                                        effect = &task_body->prefix;
                                        if (task != 0) {
                                            effect->timer3A = 20;
                                            effect->timer3C = 20;
                                            effect->initial_colors[0].word = 0x10000;
                                            effect->initial_colors[2].word = 0x804020;
                                            effect->initial_colors[3].word = 0x804020;
                                            effect->initial_colors[1].word = 0x10000;
                                            effect->mode3E = 2;
                                            effect->colors[0].word = effect->initial_colors[0].word;
                                            effect->colors[1].word = effect->initial_colors[1].word;
                                            effect->colors[2].word = effect->initial_colors[2].word;
                                            effect->colors[3].word = effect->initial_colors[3].word;
                                            task->update_callback = interpolate_quad_geometry_and_fade_colors;
                                            register_node(task, draw_linked_effect_chain);
                                            sprite = task->sprite;
                                            sprite->tpage_abr = 32;
                                            sprite->flags |= 0xC;
                                            effect->path[0] = entity->path[18];
                                            effect->path[1] = entity->path[19];
                                            effect->path[2] = entity->path[20];
                                            effect->path[3] = entity->path[12];
                                            effect->path[4] = entity->path[13];
                                            effect->path[5] = entity->path[14];
                                            effect->path[6] = entity->path[18];
                                            effect->path[7] = entity->path[19];
                                            effect->path[8] = entity->path[20];
                                            effect->path[9] = entity->path[12];
                                            effect->path[10] = entity->path[13];
                                            effect->path[11] = entity->path[14];
                                            effect->path[12] = points.point[entity->point_index].x * 8;
                                            effect->path[13] = points.point[entity->point_index].y * 8;
                                            effect->path[14] = 0;
                                            effect->path[15] = points.point[entity->point_index].x * 8;
                                            effect->path[16] = points.point[entity->point_index].y * 8;
                                            effect->path[17] = 0;
                                            coord = task->position;
                                            coord->x.w.i = entity->base[0];
                                            coord->y.w.i = entity->base[1];
                                            coord->z.w.i = entity->base[2];
                                            sprite = task->sprite;
                                            sprite->scale_y = 0x1000;
                                            sprite->scale_x = 0x1000;
                                            sprite->color.c.b = 0x80;
                                            sprite->color.c.g = 0x80;
                                            sprite->color.c.r = 0x80;
                                            task_body->sprite_source[0] = linked_effect_task_values[0];
                                            (sprite->source) = task_body->sprite_source;
                                        }

                                        if (entity->timer == saved_timer) {
                                            s32 trail_fraction;
                                            s32 interp_x;
                                            s32 interp_z;
                                            s32 interp_base;
                                            s32 out_x;
                                            saved_timer = 0;
loop_1:
                                            {
                                                interp_base = entity->path[18];
                                                interp_work = entity->path[6] - interp_base;
                                                trail_fraction = saved_timer << 1;
                                                interp_x = interp_work * trail_fraction;
                                                if (interp_x < 0) {
                                                    interp_x += 15;
                                                }
                                                out_x = interp_base * 2;
                                                interp_base = entity->path[19];
                                                interp_work = entity->path[7] - interp_base;
                                                next_entity = (Row_819A1654_Entity *)(interp_work * trail_fraction);
                                                interp_work = interp_x >> 4;
                                                out_x += interp_work;
                                                interp_x = interp_base * 2;
                                                if ((s32)next_entity < 0) {
                                                    next_entity = (Row_819A1654_Entity *)((u8 *)next_entity + 15);
                                                }
                                                interp_base = entity->path[20];
                                                interp_work = entity->path[8] - interp_base;
                                                interp_z = interp_work * trail_fraction;
                                                interp_work = (s32)next_entity >> 4;
                                                {
                                                    s32 interp_y = interp_x + interp_work;
                                                    interp_work = interp_y;
                                                }
                                                interp_base = interp_base * 2;
                                                if (interp_z < 0) {
                                                    interp_z += 15;
                                                }
                                                D_80024C50(entity, saved_context, saved_data,
                                                    (s16)out_x, (s16)interp_work,
                                                    (s16)(interp_base + (interp_z >> 4)));
                                                saved_timer++;
                                            }
                                            if (saved_timer < 16)
                                                goto loop_1;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            world = primary_actor_record;
            focus = world->target;
            if (focus != 0 && entity->timer == 1) {
                task = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
                task_body = NODE_BODY(task);
                effect = &task_body->prefix;
                if (task != 0) {
                    effect->timer3A = 13;
                    effect->timer3C = 13;
                    task->update_callback = update_effect_countdown_fields;
                    register_node(task, project_sprite_chain);
                    sprite = task->sprite;
                    sprite->depth_bias = 6;
                    sprite->flags &= 0xFFF3;
                    focus_coord = NODE_HEADER(focus)->position;
                    coord = task->position;
                    coord->x.w.i = focus_coord->x.w.i;
                    coord->y.w.i = focus_coord->y.w.i;
                    coord->z.w.i = focus_coord->z.w.i - (entity_height_offsets[focus->species] >> 1);
                    sprite = task->sprite;
                    sprite->scale_y = 0x1000;
                    sprite->scale_x = 0x1000;
                    sprite->color.c.b = 0x80;
                    sprite->color.c.g = 0x80;
                    sprite->color.c.r = 0x80;
                    task_body->sprite_source[0] = linked_effect_target_sprite_commands[0].entries[0];
                    copy_page = linked_effect_target_sprite_commands;
                    task_body->sprite_source[1] = copy_page->entries[1];
                    sprite->source = task_body->sprite_source;
                    break;
                }
            }
            break;

        case 3:
            if ((D_80082E94 & 0x8000) != 0 || --entity->timer < 0) {
                entity->state = 4;
            }
            /* fallthrough */

        case 4:
            if (linked_effect_update_flag[0] == 0) {
                g_dungeon_status.active_actor = 0;
                linked_effect_chain_count[0] = 0;
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                *((u16 *)entity - 1) |= 0x8000;
                D_800814A0[0].flags |= 0x8000;
                break;
            }
            linked_effect_update_flag[0] = 0;
            break;

        default:
            break;
        }
    }
}
