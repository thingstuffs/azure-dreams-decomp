/* Coordinate interpolation and creation of seven colored ribbon segments. */
#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct S_80168C88_2 {
    u8 pad_00[0x54];
    s16 unk_54;
} S_80168C88_2;

typedef struct S_80168C88_3 {
    s16 unk_00;
} S_80168C88_3;

extern u8 D_80166914[];
extern u8 ribbon_particle_update_address[];
extern u8 ribbon_texture_command[];
extern u8 ribbon_vertices[];

/* Returns the signed 16-bit value at step/7 along the supplied delta from the start value. */
static __inline__ s16 interpolate_value(s32 delta, s32 step, u16 start)
{
    s16 value = start + delta * step / 7;
    return value;
}

/* Builds seven colored effect segments from interpolated coordinates and decrements their source effect lifetime. */
void update_animated_textured_ribbon(EightPartTexturedRibbonBody *effect, ObjectPosition *origin, SpriteFrameState *sprite)
{
    s16 phase;
    s32 red_scaled;
    s32 green_scaled;
    s32 step;
    s32 edge;
    s32 sample_offset;
    s32 edge_offset;
    s32 axis;
    s32 dest_coord;
    u8 *shape_row;
    u8 *endpoint;
    s16 *start_coord;
    s32 scaled_delta;
    s32 segment;
    s32 segment_offset;
    ObjectNodeHeader *task;
    RibbonSegmentBody *segment_data;
    ObjectPosition *position;
    SpriteFrameState *render_data;
    u8 *vertex_base;
    SpritePartTexture *texture_data;
    SpritePartTexture *texture;
    s32 coord;
    u8 *far_coord;
    s16 ticks_left;
    u8 *coord_table;
    s32 one;

    phase = effect->phase;
    switch (phase) {
    case 0:
        if (effect->ticks_remaining < 6) {
            effect->phase++;
        }
        break;
    case 1:
        red_scaled = effect->base_red * effect->ticks_remaining;
        sprite->color.c.r = (red_scaled / 4);
        green_scaled = effect->base_green * effect->ticks_remaining;
        sprite->color.c.g = (green_scaled / 4);
        break;
    }
    step = 1;
    do {
        edge = 0;
        do {
            axis = 0;
            do {
                dest_coord = axis * 2;
                shape_row = ribbon_vertices + effect->segment_index * 0x60;
                endpoint = (u8 *)(edge * 6 + (long)shape_row);
                start_coord = (s16 *)dest_coord;
                start_coord = (s16 *)((u8 *)start_coord + (s32)endpoint);
                endpoint += dest_coord;
                scaled_delta = ((S_80168C88_2 *)endpoint)->unk_54;
                scaled_delta -= *start_coord;
                axis += 1;
                dest_coord += edge * 6 + (step * 0xC + (s32)shape_row);
                ((S_80168C88_3 *)((void *)dest_coord))->unk_00 = interpolate_value(scaled_delta, step, *start_coord);
            } while (axis < 3);
            edge += 1;
        } while (edge < 2);
        step += 1;
    } while (step < 7);

    segment = 0;
    coord_table = ribbon_vertices;
    one = 1;
    effect->frame_counter = effect->frame_counter - 1;
    segment_offset = segment;
    do {
        task = allocate_flagged_object_node(0x12);
        if (task != NULL) {
            void *init_fn = 0;
            void *callback;

            scaled_delta = (s32)(task);
            segment_data = NODE_BODY(task);
            callback = D_80166914;
            init_fn = ribbon_particle_update_address;
            segment_data->ticks_left = one;
            segment_data->unk_1A = one;
            task->update_callback = init_fn;
            register_node((void *)scaled_delta, callback);

            render_data = task->sprite;
            render_data->tpage_abr = 0x20;
            render_data->flags |= 0xC;

            position = task->position;
            position->x.v = origin->x.v;
            step = 0;
            position->y.v = origin->y.v;
            position->z.v = origin->z.v;

            render_data = task->sprite;
            render_data->scale_y = 0x1000;
            render_data->scale_x = 0x1000;
            render_data->color.c.b = 0x80;
            render_data->color.c.g = 0x80;
            render_data->color.c.r = 0x80;

            do {
                segment_data->colors[step].c.r = sprite->color.c.r;
                segment_data->colors[step].c.g = sprite->color.c.g;
                segment_data->colors[step].c.b = sprite->color.c.b;
                step += 1;
            } while (step < 4);

            if (segment == 0) {
                segment_data->colors[1].c.b = 0;
                segment_data->colors[1].c.g = 0;
                segment_data->colors[1].c.r = 0;
                segment_data->colors[0].c.b = 0;
                segment_data->colors[0].c.g = 0;
                segment_data->colors[0].c.r = 0;
            }
            if (segment == 6) {
                segment_data->colors[3].c.b = 0;
                segment_data->colors[3].c.g = 0;
                segment_data->colors[3].c.r = 0;
                segment_data->colors[2].c.b = 0;
                segment_data->colors[2].c.g = 0;
                segment_data->colors[2].c.r = 0;
            }

            render_data->depth_bias = 0;
            __builtin_memcpy(&segment_data->texture, ribbon_texture_command, sizeof(segment_data->texture));

            edge = 0;
            sample_offset = segment_offset;
            /* BYTES: Named vertex rows change the loop setup and the node pointer used by earlier stores. */
            vertex_base = (u8 *)segment_data;
            texture_data = &segment_data->texture;
            render_data->source = texture_data;
            texture_data->u0 += effect->segment_index * 4;
            texture = render_data->source;
            texture->v0 += (effect->frame_counter & 3) * 8;

            do {
                coord = 0;
                edge_offset = (one - edge) * 6;
                start_coord = (s16 *)(vertex_base + 0x80);
                dest_coord = (s32)(vertex_base + 0x74);
                do {
                    *(u16 *)dest_coord = *(u16 *)(coord * 2 + (edge_offset + (sample_offset + (effect->segment_index * 0x60 + (s32)coord_table))));
                    dest_coord += 2;
                    far_coord = (u8 *)(sample_offset + (effect->segment_index * 0x60 + (s32)coord_table)) + 0xC;
                    *start_coord = *(u16 *)(coord * 2 + (edge_offset + (s32)far_coord));
                    start_coord += 1;
                    coord += 1;
                } while (coord < 3);
                edge += 1;
                vertex_base += 6;
            } while (edge < 2);
        }
        segment += 1;
        segment_offset += 0xC;
    } while (segment < 7);

    ticks_left = effect->ticks_remaining - 1;
    effect->ticks_remaining = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
