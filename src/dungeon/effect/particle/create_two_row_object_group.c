#include "shared/gpu_packets.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "sdk/libc.h"
#include "dungeon/effect/particle.h"
/* One native TU; source order follows the complete ledger cohort. */
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/node/registration.h"
#include "engine/node/allocation.h"
#include "slus.h"
#include "dungeon/level.h"
#include "sdk/libgpu.h"
#include "engine/graphics.h"


/* Creates up to sixteen objects in two rows with a shared payload. */
void create_two_row_object_group(void *payload, s16 value_scale) {
    s32 row = 1;
    s32 column;
    do {
        for (column = 7; column >= 0; column--) {
            ObjectNodeHeader *object = allocate_flagged_object_node(2);
            if (object != 0) {
                TwoRowObjectGroupBody *data = NODE_BODY(object);
                data->unk_00 = 0;
                data->unk_02 = 0x20;
                data->row = row;
                data->angle = (column << 9) + (row == 0 ? 0x100 : 0);
                __builtin_memcpy(&data->unk_20, payload, sizeof(data->unk_20));
                data->unk_06 = GetClut(value_scale << 4, 0x1F8);
                object->update_callback = update_rotating_effect_vertices;
                register_node(object, draw_linked_textured_quads);
            }
        }
        row--;
    } while (row >= 0);
}
#include "shared/game_work.h"


extern s32 RotTransPers(void *, s32 *, s32 *, s32 *);

/* Build textured quad packets from a linked list and insert them into the ordering table. */
s32 draw_linked_textured_quads(TwoRowObjectGroupBody *first_quad) {
    TwoRowObjectGroupBody *quad_data;
    PolyFT4 *packet;
    GameWork *render_state;
    s32 scratch;
    s32 depth;
    /* The bucket address and next node share a register. */
    register void *link;
    /* Frame offset 0x70 starts orderTag. The first drawable bucket is 16 words later. */
    enum { FIRST_BUCKET = 0x70 / sizeof(u32) + GPU_ORDER_DEPTH_BASE };
    u32 *depth_base;
    register s32 link_addr;
    s32 tile_index;
    s32 u_offset;
    s8 u_left;
    s8 u_right;
    s32 v_offset;
    s8 v_top;
    s8 v_bottom;
    u32 addr_mask;
    u32 tag_mask;

    quad_data = first_quad;
    render_state = &g_game_work;
    addr_mask = 0x00FFFFFF;
    tag_mask = 0xFF000000;

    do {
        packet = render_state->draw_buffer->packetCursor;
        render_state->draw_buffer->packetCursor = packet + 1;

        depth = RotTransPers(&quad_data->points[0],
                              &packet->xy0, &scratch, &scratch);
        depth += RotTransPers(&quad_data->points[1],
                               &packet->xy1, &scratch, &scratch);
        depth += RotTransPers(&quad_data->points[2],
                               &packet->xy2, &scratch, &scratch);
        depth += RotTransPers(&quad_data->points[3],
                               &packet->xy3, &scratch, &scratch);
        depth = (depth >> 2) - 8;

        if ((u32)depth < 0x1E0U) {
            scratch = 0xFF - ((s16)quad_data->unk_02);
            packet->colorCode = *(s32 *)&quad_data->color;
            SetPolyFT4(packet);
            SetSemiTrans(packet, 1);

            packet->tpage = quad_data->unk_04;
            packet->clut = quad_data->unk_06;

            tile_index = (s16)(((s16)quad_data->unk_02) % 8);
            scratch = tile_index;

            u_offset = (tile_index % 4) << 5;
            u_left = u_offset - 0x80;
            u_right = u_offset - 0x61;
            packet->u1 = u_left;
            packet->u0 = u_left;
            packet->u3 = u_right;
            packet->u2 = u_right;

            v_offset = (scratch / 4) << 5;
            v_top = v_offset + 0x40;
            v_bottom = v_offset + 0x5F;
            packet->v2 = v_top;
            packet->v0 = v_top;
            packet->v3 = v_bottom;
            packet->v1 = v_bottom;

            link_addr = depth << 2;
            depth_base = (u32 *)((u32)link_addr + (unsigned long)render_state->draw_buffer);
            packet->tag = (packet->tag & tag_mask) |
                (depth_base[FIRST_BUCKET] & addr_mask);
            link_addr += (s32)render_state->draw_buffer;
            link = (u32 *)link_addr;
            depth_base = link;
            depth_base[FIRST_BUCKET] =
                (depth_base[FIRST_BUCKET] & tag_mask) |
                ((u32)packet & addr_mask);
        }

        link = NODE_HEADER(quad_data)->chain_next;
        quad_data = NODE_BODY(link);
    } while (link != 0);

    return 0;
}
#include "shared/object_flags.h"

#ifndef NULL
#define NULL 0
#endif


typedef struct WorkBlock {
    s16 *source_vertices;
    s16 *dest_vertices;
    s32 rot_xy;
    u16 rot_z;
    s32 trans_xy;
    s32 trans_z_word;
    s16 vertex_count;
    s16 rotation_mode;
    s16 unk1C;
    s16 unk1E;
    s16 v0_x;
    s16 v0_y;
    s16 v0_z;
    s16 unk26;
    s16 v1_x;
    s16 v1_y;
    s16 v1_z;
} WorkBlock;

s32 rsin(s32);

/* Update the effect vertices, animate their color, and advance the rotation. */
void update_rotating_effect_vertices(TwoRowObjectGroupBody *effect_data) {
    WorkBlock work;
    s32 index;
    s32 color_step;
    s32 color_value;
    s32 updated_value;
    s32 phase_value;
    s32 phase_value_2;
    s32 state;

    work.v1_x = 0;
    work.v0_x = 0;
    if (effect_data->row != 0) {
        work.v0_y = 0x30;
        work.v1_y = effect_data->unk_02 + 0x30;
    } else {
        phase_value_2 = effect_data->unk_02;
        work.v1_y = 0x30;
        work.v0_y = (phase_value_2 * 2) + 0x40;
    }
    work.v0_z = (s16)(rsin(((s16)effect_data->unk_02 - 0x20) << 6) >> 6);
    work.source_vertices = &work.v0_x;
    work.v1_z = 0;
    work.vertex_count = 2;
    phase_value = ((u16)effect_data->angle);
    work.rot_xy = 0;
    work.trans_z_word = 0;
    work.trans_xy = 0;
    work.rotation_mode = 0;
    work.rot_z = phase_value;
    for (index = 0; index < 2; index++) {
        work.dest_vertices = (s16 *)&effect_data->points[index * 2];
        transform_rotated_vertices(&work);
        work.rot_z += 0x200;
    }

    for (index = 3; index >= 0; index--) {
        effect_data->points[index].unk_00 += effect_data->unk_20.unk_20;
        effect_data->points[index].unk_02 += effect_data->unk_20.unk_22;
        effect_data->points[index].unk_04 += effect_data->unk_20.unk_24;
    }

    state = (s16)effect_data->unk_00;
    switch (state) {
    case 0:
        effect_data->color.at00.v = 0;
        effect_data->unk_04 = GetTPage(0, 1, 0x2C0, 0x100);
        effect_data->color_step = 0x242424;
        effect_data->unk_00 = (effect_data->unk_00 + 1);
    case 1:
        effect_data->color.at00.v = effect_data->color.at00.v
            + effect_data->color_step;
        color_step = 0;
        if (effect_data->color.at03.v != 0) {
            phase_value = GetTPage(0, 3, 0x2C0, 0x100);
            color_value = 0xFFFFFF;
            color_step = 0x101010;
            state = (effect_data->unk_00);
            effect_data->unk_04 = phase_value;
            effect_data->color.at00.v = color_value;

            effect_data->color_step = color_step;
            state += 1;
            effect_data->unk_00 = state;
        }
        break;
    case 2:
        effect_data->color.at00.v = effect_data->color.at00.v
            - effect_data->color_step;
        color_step = 0;
        if ((u8)effect_data->color.at00.v == 0x7F) {
            phase_value = GetTPage(0, 3, 0x2C0, 0x100);
            color_value = 0xA0A0A0;
            color_step = 0x101010;
            state = (effect_data->unk_00);
            effect_data->unk_04 = phase_value;
            effect_data->color.at00.v = color_value;

            effect_data->color_step = color_step;
            state += 1;
            effect_data->unk_00 = state;
        }
        break;
    case 3:
        color_step = effect_data->color_step;
        updated_value = effect_data->color.at00.v - color_step;
        effect_data->color.at00.v = updated_value;
        color_value = effect_data->color_step;
        if (color_value > 0x80808) {
            effect_data->color_step = color_value + 0xFFFEFEFF;
        }
        if (effect_data->color.at00.v < 0) {
            effect_data->color.at00.v = 0;
            NODE_HEADER(effect_data)->flags = (u16)(NODE_HEADER(effect_data)->flags | 0x8000);
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    phase_value = effect_data->unk_02;
    phase_value <<= 0x10;
    updated_value = phase_value >> 0xE;
    phase_value >>= 0x11;
    index = updated_value + phase_value;
    phase_value = effect_data->row;
    updated_value = effect_data->angle;
    if (phase_value == 0) {
        updated_value -= index;
    } else {
        updated_value += index;

    }
    effect_data->angle = updated_value;
    phase_value = effect_data->unk_02;
    effect_data->unk_02 = phase_value - 1;
}
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"

typedef struct ScatteredObjectSpawnerBody {
    u8 pad_00[0x10];
    s16 ground_height;
    u8 pad_12[0x36];
    s16 ticks_left;
} ScatteredObjectSpawnerBody;

/* Create an object at the source position and initialize its data. */
void create_source_positioned_object(ObjectPosition *source_pos, s16 initial_value) {
    ScatteredObjectSpawnerBody *object_data;
    ObjectNodeHeader *object;

    object = allocate_list_node(0x312, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = spawn_scattered_timed_objects;
        object->position->x.w.i = source_pos->x.w.i;
        object->position->y.w.i = source_pos->y.w.i;
        object_data = NODE_BODY(object);
        object->position->z.w.i = source_pos->z.w.i;
        object_data->ground_height = sample_terrain_surface_height((u16)source_pos->x.w.i, (u16)source_pos->y.w.i,
            source_pos->z.w.i - 0x80);
        object_data->ticks_left = initial_value;
    }
}
#include "shared/slus_callbacks.h"


/* Spawns up to 13 scattered objects and marks the owner finished when its timer expires. */
void spawn_scattered_timed_objects(ScatteredObjectSpawnerBody *owner, ObjectPosition *position)
{
    s32 remaining;
    SpriteSourceEntry *link;
    ObjectNodeHeader *object;
    SpriteFrameState *node;
    u8 *work;
    ScatteredTimedEffectBody *timed;
    s32 offset_roll_a;
    s32 spread_roll_b;
    s32 spread_roll_a;
    s32 divisor;
    s32 height_delta;
    void *link_value;
    u16 timer;
    u16 target_height;
    ObjectPosition *part;

    remaining = 12;
    link = &secondary_sprite;
    do {
        object = allocate_list_node(0x312, &scene_object_list_anchor.next);
        if (object != 0) {
            object->update_callback = update_timed_effect_animation;
            register_node(object, project_sprite_chain);
            node = object->sprite;
            work = (u8 *)object;
            work += 0x20;

            offset_roll_a = rand();
            {
                const s32 offset_roll_b = rand();
                s32 offset_sum;
                part = object->position;
                offset_sum = offset_roll_a % 64 + offset_roll_b % 64 - 64;
                part->x.w.i =
                    position->x.w.i + offset_sum / 2;
            }

            spread_roll_a = rand();
            spread_roll_b = rand();
            object->position->y.w.i =
                position->y.w.i + (spread_roll_a % 64 + spread_roll_b % 64 - 64) / 2;

            object->position->z.w.i = owner->ground_height;
            timed = (ScatteredTimedEffectBody *)work;
            timed->landing_height = position->z.w.i;

            divisor = (rand() & 3) + 4;
            height_delta = position->z.v;
            height_delta -= owner->ground_height << 16;
            object->position->velocity_z.v = height_delta / divisor;

            node->flags |= 0xC;
            node->scale_x = 0x1000;
            node->scale_y = 0x200;
            if (rand() & 1) {
                node->flags |= 1;
            }
            node->tpage_abr = 0x60;
            node->color.word = 0xC06060;
            node->frame_entry = link;
            link_value = link->source;
            node->frame_index = 0;
            node->frame_ticks = 0;
            node->source = link_value;
            target_height = position->z.w.i;
            timed->ticks_left = 4;
            timed->landing_height = target_height;
        }
        remaining--;
    } while (remaining >= 0);

    timer = owner->ticks_left - 1;
    owner->ticks_left = timer;
    if ((timer << 16) <= 0) {
        NODE_HEADER(owner)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

}
#include "records/Rec_D_80082E80.h"






/* Updates a timed effect's animation and motion, marking it for removal when finished. */
void update_timed_effect_animation(ScatteredTimedEffectBody *effect, ObjectPosition *motion, SpriteFrameState *visual) {
    s32 phase;
    s32 ticks_left;
    s32 next_phase;

    phase = effect->phase;
    ticks_left = effect->ticks_left - 1;
    effect->ticks_left = ticks_left;
    switch (phase) {
    case 0:
        visual->scale_x = (u16) (visual->scale_x
            - ((rand() & 0xFF) + 0x300));
        visual->scale_y = (u16) (visual->scale_y
            + ((rand() & 0xFF) + 0x200));
        if ((s16) effect->ticks_left > 0) {
            break;
        }
        next_phase = (u16)effect->phase + 1;
        effect->phase = (s16)next_phase;
        break;

    case 1:
        visual->color.word = (s32) (visual->color.word
            + 0xFFF3F3F4);
        motion->velocity_z.v = (motion->velocity_z.v - ((rand() & 0xFF)
            << 0xA));
        if (motion->z.w.i < effect->landing_height) {
            phase = 4;
            effect->ticks_left = phase;
            next_phase = (u16)effect->phase + 1;
            effect->phase = (s16)next_phase;
        }
        break;

    case 2:
        if ((ticks_left << 0x10) <= 0) {
            NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    if (effect->phase != 0) {
        motion->z.v = (s32) (motion->z.v
            + motion->velocity_z.v);
        advance_sprite_animation_and_textures(visual);
    }
}

/* The parent position, facing and lifetime are set by create_two_effect_groups. */
typedef struct JitteredGroupEffectBody {
    ObjectPosition *origin;
    s16 mode;
    s16 ticks_left;
    u8 pad08[0x22];
    s16 facing;
} JitteredGroupEffectBody;

/* Creates two groups of four effects using the source position and visual state. */
void create_two_effect_groups(ObjectPosition *position, SpriteFrameState *source_visual, ActorRecord *source_arg, s16 effect_param) {
    void (*callback)(JitteredGroupEffectBody *, ObjectPosition *, SpriteFrameState *);
    s32 scale;
    s16 saved_param;
    s32 effects_left;
    s32 group_step;
    u16 visual_flags;
    u16 source_offset;
    s32 visual_word;
    SpriteFrameState *visual;
    JitteredGroupEffectBody *effect_state;
    ObjectNodeHeader *effect;

    saved_param = effect_param;
    group_step = 3;
    callback = advance_jittered_effect_modes;
    scale = 0x1000;
    do {
        effects_left = 3;
        do {
            effect = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (effect != 0) {
                effect->update_callback = callback;
                visual = effect->sprite;
                /* BYTES: The facing is stored through the node base. A pointer to the body assigned before this store changes the generated code. */
                ((JitteredGroupEffectBody *)NODE_BODY(effect))->facing = source_arg->facing;
                visual_word = source_visual->animation_resource;
                visual->scale_y = scale;
                visual->scale_x = scale;
                visual->animation_resource = visual_word;
                visual_flags = source_visual->flags;
                visual->flags = visual_flags;
                source_offset = source_visual->clut;
                visual->color.word = 0x808080;
                visual->flags = (u16)(visual_flags | 0xC);
                visual->clut =
                    (s16)(source_offset - 0x80);
                effect_state = NODE_BODY(effect);
                effect_state->origin = position;
                effect->position->x.w.i =
                    position->x.w.i;
                effect->position->y.w.i =
                    position->y.w.i;
                effect->position->z.w.i =
                    position->z.w.i;
                effect_state->ticks_left = saved_param;
                effect_state->mode = (s16)(group_step != 0);
                visual->frameTable = source_visual->frameTable;
            }
        } while (--effects_left >= 0);
        group_step -= 3;
    } while (group_step >= 0);
}

/* Jitter the position and advance the effect through its modes and countdown. */
void advance_jittered_effect_modes(JitteredGroupEffectBody *state, ObjectPosition *position, SpriteFrameState *effect) {
    u8 *frames;

    position->x.w.i = state->origin->x.w.i + (rand() % 11) - 5;
    position->y.w.i = state->origin->y.w.i + (rand() % 11) - 5;
    position->z.w.i = state->origin->z.w.i + (rand() % 11) - 5;

    switch (state->mode) {
    case 0:
        effect->tpage_abr = 0x60;
        effect->color.word = 0x00303030;
        state->mode += 1;
        return;
    case 1:
        register_node(NODE_HEADER(state), project_sprite_chain);
        frames = effect->frameTable;
        select_sprite_entry(effect, frames[((g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9) & 7], 0);
        state->mode += 1;
        return;
    case 2:
        advance_sprite_animation_and_textures(effect);
        {
            s16 remaining = state->ticks_left - 1;
            state->ticks_left = remaining;
            if (remaining <= 0) {
                NODE_HEADER(state)->flags |= NODE_REMOVE;
                object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            }
        }
    default:
        return;
    }

    return;
}

/* Subtracts the limit when available, otherwise marks the record and global flags. */
void expire_node_when_counter_below_limit(ViperTrailBody *trail) {
    s32 current = trail->color;
    s32 limit = trail->color_step;

    if (current >= limit) {
        trail->color = current - limit;
        return;
    }
    NODE_HEADER(trail)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

typedef struct {
    SVECTOR point;
    VertexTransformRequest request;
} Transform;
extern s32 rsin(s32);
extern s32 RotTransPers4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *);
/* Draw linked items as fading textured quads along interpolated, oscillating paths. */
s32 draw_fading_linked_quads(ViperTrailBody *item)
{
    SVECTOR local_vertices[4];
    SVECTOR quad_vertices[4];
    Transform transform;
    s32 projection_scratch;
    GpuContext *draw_context;
    s32 quad_index;
    s32 accum_x;
    s32 accum_y;
    s32 accum_z;
    s32 delta_x;
    s32 delta_y;
    s32 delta_z;
    s32 z_phase;
    s32 address_mask;
    GpuContext **context_slot;
    context_slot = &g_game_work.draw_buffer;
    address_mask = 0x00FFFFFF;
    for (;;) {
        s32 left_x = (-item->width) >> 1;
        s32 near_z;
        s32 right_x;
        s32 far_z;
        s32 color;
        s32 offset_phase;
        ViperTrailBody *current_item;
        ObjectNodeHeader *next_node;
        local_vertices[1].vx = left_x;
        local_vertices[0].vx = left_x;
        near_z = (-item->height) >> 1;
        local_vertices[2].vz = near_z;
        local_vertices[0].vz = near_z;
        right_x = left_x + ((u16) item->width);
        local_vertices[3].vx = right_x;
        local_vertices[2].vx = right_x;
        far_z = near_z + ((u16) item->height);
        local_vertices[3].vz = far_z;
        local_vertices[1].vz = far_z;
        local_vertices[3].vy = 0;
        local_vertices[2].vy = 0;
        local_vertices[1].vy = 0;
        local_vertices[0].vy = 0;
        quad_index = 0;
        current_item = item;
        z_phase = item->vertical.phase;
        offset_phase = item->horizontal.phase;
        color = item->color;
        delta_x = item->x1 - item->x0;
        delta_y = item->y1 - item->y0;
        delta_z = item->z1 - item->z0;
        if (item->count >= 0) {
            accum_z = 0;
            accum_y = accum_z;
            accum_x = accum_y;
            do {
                PolyFT4 *primitive;
                u32 *ordering_entry;
                s32 ordering_index;
                s32 wave_value;
                u8 u_start;
                u8 u_end;
                u8 v_start;
                u8 v_end;
                wave_value = rsin(offset_phase);
                transform.point.vx = (wave_value * current_item->horizontal.amplitude) >> 12;
                transform.point.vz = 0;
                transform.point.vy = 0;
                transform.request.source = &transform.point;
                transform.request.destination = &transform.point;
                transform.request.rotation.vz = current_item->facing;
                transform.request.translation.vx = current_item->x0 + (accum_x / current_item->count);
                transform.request.translation.vy = current_item->y0 + (accum_y / current_item->count);
                wave_value = rsin(z_phase);
                transform.request.translation.vz = (current_item->z0 + (accum_z / current_item->count))
                    + ((wave_value * current_item->vertical.amplitude) >> 12);
                transform.request.count = 1;
                transform.request.rotation_mode = 0;
                transform_rotated_vertices(&transform.request);
                quad_vertices[1].vx = transform.point.vx - (((s16) current_item->width) >> 1);
                quad_vertices[0].vx = quad_vertices[1].vx;
                quad_vertices[3].vx = quad_vertices[0].vx + current_item->width;
                quad_vertices[2].vx = quad_vertices[3].vx;
                quad_vertices[2].vz = transform.point.vz - (((s16) current_item->height) >> 1);
                quad_vertices[0].vz = quad_vertices[2].vz;
                quad_vertices[3].vz = quad_vertices[2].vz + current_item->height;
                quad_vertices[1].vz = quad_vertices[3].vz;
                quad_vertices[3].vy = transform.point.vy;
                quad_vertices[2].vy = quad_vertices[3].vy;
                quad_vertices[1].vy = quad_vertices[2].vy;
                quad_vertices[0].vy = quad_vertices[1].vy;
                z_phase += current_item->vertical.phase_step;
                {
                    GpuContext *context = *context_slot;
                    primitive = context->packetCursor;
                    offset_phase += current_item->horizontal.phase_step;
                    /* The renderer reserves 0x34 bytes for each 0x28-byte quad. */
                    context->packetCursor = (u8 *)primitive + 0x34;
                }
                ordering_index = RotTransPers4(&quad_vertices[0], &quad_vertices[1],
                    &quad_vertices[2], &quad_vertices[3], &primitive->xy0, &primitive->xy1, &primitive->xy2, &primitive->xy3,
                    &projection_scratch, &projection_scratch) - 8;
                if (((u32) ordering_index) < 0x1E0) {
                    primitive->colorCode = color;
                    SetPolyFT4((struct POLY_FT4 *)primitive);
                    SetSemiTrans(primitive, 1);
                    primitive->tpage = current_item->tpage;
                    primitive->clut = current_item->clut;
                    u_start = current_item->u0;
                    primitive->u1 = u_start;
                    primitive->u0 = u_start;
                    u_end = current_item->u0 + current_item->du;
                    primitive->u3 = u_end;
                    primitive->u2 = u_end;
                    v_start = current_item->v0;
                    primitive->v2 = v_start;
                    primitive->v0 = v_start;
                    v_end = current_item->v0 + current_item->dv;
                    primitive->v3 = v_end;
                    primitive->v1 = v_end;
                    {
                        GpuContext *context = *context_slot;
                        GpuContext *ordering_context;
                        u32 chain_tag;
                        chain_tag = (primitive->tag & 0xFF000000) |
                            ((&context->orderTag[GPU_ORDER_DEPTH_BASE])[ordering_index] & address_mask);
                        *(u32 *)&primitive->tag = chain_tag;
                        draw_context = *context_slot;
                        ordering_context = draw_context;
                        (&ordering_context->orderTag[GPU_ORDER_DEPTH_BASE])[ordering_index] =
                            ((&ordering_context->orderTag[GPU_ORDER_DEPTH_BASE])[ordering_index] & 0xFF000000)
                            | (((u32) primitive) & address_mask);
                    }
                }
                if (color > 0x80807) {
                    color -= 0x80808;
                }
                accum_z += delta_z;
                accum_y += delta_y;
                accum_x += delta_x;
                quad_index++;
            }
            while (quad_index <= current_item->count);
        }
        next_node = NODE_HEADER(item)->chain_next;
        if (next_node == 0) {
            break;
        }
        item = NODE_BODY(next_node);
    }

    return 0;
}

extern void PushMatrix(void);
#include "sdk/libgte_matrix.h"
extern void SetRotMatrix(void *matrix);
extern void SetTransMatrix(void *values);
extern void RotTrans(void *vertex, void *coordinates, s32 *result);
extern void RotMatrix(void *transform_fields, void *matrix);
extern void RotMatrixX(s16 value, void *matrix, s32 diagonal_value, s32 last_column_index_index);
extern struct MATRIX *RotMatrixY(s32 value, void *matrix);
extern struct MATRIX *RotMatrixZ(s32 value, void *matrix);

/* Transforms source_vertices using the selected rotation matrix and stores their coordinates. */
void transform_rotated_vertices(void *transform_data) {
    VertexTransformRequest *transform = transform_data;
    union {
        s16 rotation_matrix[9];
        struct {
            s8 pad1[0x14];
            s32 input_0;
            s32 input_1;
            s32 input_2;
            s32 output_x;
            s32 output_y;
            s32 output_z;
        } s;
    } scratch;
    s32 column_index;
    s16 *matrix_row;
    s16 *row_start;
    s16 *matrix_cell;
    s32 index;
    s32 last_column_index;
    s32 diagonal_value;
    s32 vertex_byte_offset = 0;
    SVECTOR *source_vertices;
    SVECTOR *vertex;
    void *output_coordinates;

    PushMatrix();
    scratch.s.input_0 = transform->translation.vx;
    scratch.s.input_1 = transform->translation.vy;
    scratch.s.input_2 = transform->translation.vz;
    SetTransMatrix(scratch.rotation_matrix);
    if (transform->rotation_mode == 0) {
        RotMatrix(&transform->rotation.vx, scratch.rotation_matrix);
    } else {
        index = 2;
        if (transform->rotation_mode != 0x8000) {
            last_column_index = index;
            diagonal_value = 0x1000;
            matrix_row = scratch.rotation_matrix + 6;
            do {
                column_index = last_column_index;
                row_start = matrix_row;
                do {
                    matrix_cell = (s16 *) ((column_index << 1) + (unsigned long)row_start);
                    if (index == column_index) {
                        *matrix_cell = diagonal_value;
                    } else {
                        *matrix_cell = 0;
                    }
                    column_index--;
                } while (column_index >= 0);
                index--;
                matrix_row -= 3;
            } while (index >= 0);
            if (transform->rotation_mode == 1) {
                RotMatrixX(transform->rotation.vx, scratch.rotation_matrix, diagonal_value, last_column_index);
                RotMatrixY(transform->rotation.vy, scratch.rotation_matrix);
                RotMatrixZ(transform->rotation.vz, scratch.rotation_matrix);
            }
        }
    }
    SetRotMatrix(scratch.rotation_matrix);
    index = 0;
    if (transform->count > 0) {
        output_coordinates = &scratch.s.output_x;
        do {
            vertex_byte_offset = index * sizeof(SVECTOR);
            source_vertices = transform->source;
            RotTrans(&source_vertices[index], output_coordinates, &column_index);
            vertex = transform->destination;
            vertex[index].vx = scratch.s.output_x;
            vertex = transform->destination;
            vertex[index].vy = scratch.s.output_y;
            /* The Z store reuses the byte offset computed before RotTrans. */
            vertex_byte_offset = (s32)transform->destination + vertex_byte_offset;
            *(u16 *) (vertex_byte_offset + 4) = scratch.s.output_z;
            index++;
            if (index >= transform->count) {
                break;
            }
            output_coordinates = &scratch.s.output_x;
        } while (1);
    }
    PopMatrix();
}
