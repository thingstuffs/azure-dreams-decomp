#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/system.h"
#include "dungeon/effect/particle.h"
#include "sdk/memory.h"

#ifndef NULL
#define NULL 0
#endif

extern u8 ribbon_texture_command[12];

/* Advances the color fade and creates two rows of animated textured geometry. */
/* Fades the effect color while creating two textured rows with copied vertices and cycling texture
 * coordinates. */
void emit_multi_form_ring_geometry(MultiFormSegmentRingBody *animation, ObjectPosition *origin, SpriteFrameState *sprite)
{
    s32 bottom_y;
    u16 tick_count;
    s32 frame_count;
    register s32 color_index;
    s32 vertex_index;
    s32 axis;
    s32 row;
    s32 one;
    s32 top_y;
    ObjectNodeHeader *object;
    RibbonSegmentBody *part;
    SpriteFrameState *effect;
    ObjectPosition *position;
    SpritePartTexture *texture;
    u8 *src_vertices;
    u8 *dst_vertices;
    s16 *src_coord;
    s16 *dst_coord;
    s32 state;

    state = animation->phase;
    switch ((u32)state) {
    case 0:
        sprite->color.c.r =
            (animation->base_r * (50 - animation->phase_timer)) / 10;
        sprite->color.c.g =
            (animation->base_g * (50 - animation->phase_timer)) / 10;
        sprite->color.c.b =
            (animation->base_b * (50 - animation->phase_timer)) / 10;
        animation->phase_timer--;
        if (animation->phase_timer >= 41) {
            break;
        }
        animation->phase++;
        break;

    case 2:
        animation->phase_timer++;
        if (animation->phase_timer < 20) {
            break;
        }
        animation->phase_timer = 0;
        animation->phase++;
        break;

    case 3:
        animation->phase_timer = 20;
        animation->phase++;
        break;

    case 4:
        animation->phase_timer--;
        sprite->color.c.r =
            (animation->base_r * animation->phase_timer) / 20;
        sprite->color.c.g =
            (animation->base_g * animation->phase_timer) / 20;
        sprite->color.c.b =
            (animation->base_b * animation->phase_timer) / 20;
        if (animation->phase_timer > 0) {
            break;
        }
        animation->phase++;
        break;

    case 5:
        (NODE_HEADER(animation)->flags) |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    row = 0;
    one = 1;
    top_y = -0x20;
    animation->frame_count++;
    for (;;) {
        object = allocate_flagged_object_node(0x12);
        part = NODE_BODY(object);
        if (object != NULL) {
            part->ticks_left = one;
            part->unk_1A = one;
            object->update_callback = D_8016E4A4;
            register_node(object, D_8016E450);

            effect = object->sprite;
            state = effect->flags;
            effect->tpage_abr = 0x20;
            state |= 0xC;
            effect->flags = state;

            position = object->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            color_index = 0;
            position->z.v = origin->z.v;
            effect = object->sprite;
            effect->scale_y = 0x1000;
            effect->scale_x = 0x1000;
            effect->color.c.b = 0x80;
            effect->color.c.g = 0x80;
            effect->color.c.r = 0x80;

            do {
                part->colors[color_index].c.r = sprite->color.c.r;
                part->colors[color_index].c.g = sprite->color.c.g;
                part->colors[color_index].c.b = sprite->color.c.b;
                color_index++;
            } while (color_index < 4);

            if (row == one) {
                part->colors[1].c.b = 0;
                part->colors[1].c.g = 0;
                part->colors[1].c.r = 0;
                part->colors[0].c.b = 0;
                part->colors[0].c.g = 0;
                part->colors[0].c.r = 0;
            }

            effect->depth_bias = 0;
            memcpy(&part->texture, ribbon_texture_command, sizeof(part->texture));

            vertex_index = 0;
            src_vertices = (u8 *)animation;
            dst_vertices = (u8 *)part;
            texture = &part->texture;
            effect->source = texture;
            texture->u0 += animation->texture_column * 4;
            texture = effect->source;
            frame_count = animation->frame_count;
            texture->v0 += (frame_count & 3) << 3;

            do {
                axis = 0;
                dst_coord = (s16 *)(dst_vertices + 0x74);
                src_coord = (s16 *)(src_vertices + 0x74);
                do {
                    *dst_coord = *src_coord;
                    src_coord++;
                    axis++;
                    dst_coord++;
                } while (axis < 3);
                src_vertices += 6;
                vertex_index++;
                dst_vertices += 6;
            } while (vertex_index < 4);

            part->start[1][2] = top_y;
            part->start[0][2] = top_y;
            bottom_y = -(row << 5);
            part->end[1][2] = bottom_y;
            part->end[0][2] = bottom_y;
        }
        row++;
        top_y -= 0x20;
        if (row < 2) {
            continue;
        }

        if (animation->phase < 5) {
            tick_count = animation->sound_timer;
            animation->sound_timer = tick_count + 1;
            if ((tick_count & 0xF) == 1) {
                play_sound_if_enabled(0x60E);
            }
        }

        break;
    }
}
