/* Sprite display cancellation flags and per-node transform, draw and update dispatch. */
#include "slus/gp_shared_8099c.h"
#include "engine/object.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "slus/data.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "engine/window/cursor_body.h"
#include "shared/sprite_part_command.h"

/* Shared display-cancellation state; retail initializes it to zero. */
s32 object_render_cancel_switch = 0;


/* obj_disp23_cancel_sw_set: sets the display cancellation switch and returns it. */

/* Stores the supplied object_render_cancel_switch and returns the stored value. */
s32 obj_disp23_cancel_sw_set(s32 cancel_switch)
{
    object_render_cancel_switch = cancel_switch;
    return cancel_switch;
}



/*
 * Composes each linked object transform with its parent and the render rotation, then projects
 * flipped sprite rectangles and queues those with a corner in the screen margin. Applies
 * texture-page, CLUT, and draw-flag overrides, invokes each node callback after saving the
 * primitive cursor, and restores the matrix stack.
 */
s32 draw_linked_sprite_nodes(DRAW_DESC *first_node, ObjectPosition *first_transform, SpriteFrameState *sprite) {
    SpriteLinkedScratch *scratch;
    ObjectPosition *transform;
    SpriteFrameState *context;
    WindowModel *object;
    SpritePartCommand *part;
    SpriteQuadPacket *primitive;
    GpuContext *render_state;
    GameWork *work;
    ObjectNodeHeader *next_node;
    MATRIX *matrix;
    void *translation;
    void *work_matrix;
    DRAW_DESC *node; /* the bodies without an extra drawer keep the room of its two rectangles unused */
    void (*callback)(struct WindowDrawDescriptor *);
    u8 left_u;
    u8 top_v;
    s32 coord;
    s32 third_visible;
    s32 corner_visible;
    s32 context_flags;
    u8 *prim_cursor;
    s32 sum_u;
    s32 sum_v;
    s32 visible;
    s32 visible_corners;

    node = first_node;
    transform = first_transform;
    context = sprite;

    work = &g_game_work;
    scratch = LINKED_SPRITE_SCRATCH;
    if (object_render_cancel_switch != 0) {
        return 0;
    }

    matrix = &scratch->matrix.transform;
    translation = &scratch->translation.vx;
    work_matrix = &scratch->work_matrix.m[0][0];

    render_state = g_game_work.draw_buffer;
    prim_cursor = render_state->packetCursor;
    scratch->ordering_table = render_state->orderTag;
    scratch->input.vz = 0x1000;
    scratch->translation.vz = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    scratch->packet_cursor = prim_cursor;
    PushMatrix();

    while (1) {
        object = node->render.model;
        callback = node->render.draw_callback;
        scratch->ordering_depth = object->ordering_depth;
        context_flags = context->flags;
        part = context->source;
        scratch->context_flags = context_flags;
        scratch->input.vx = object->scale_x;
        scratch->input.vy = object->scale_y;
        scratch->input.vz = object->scale_z;

        if (object->parent == 0) {
            scratch->translation.vx = transform->x.w.i;
            scratch->translation.vy = transform->y.w.i;
            scratch->translation.vz = transform->z.w.i;
            TransMatrix(matrix, translation);
            RotMatrix(&object->rotation_x, matrix);
            ScaleMatrix(matrix, &scratch->input);

            object->matrix.words.rotation_row0_xy = scratch->matrix.words.rotation_row0_xy;
            object->matrix.words.rotation_row0_z_row1_x = scratch->matrix.words.rotation_row0_z_row1_x;
            object->matrix.words.rotation_row1_yz = scratch->matrix.words.rotation_row1_yz;
            object->matrix.words.rotation_row2_xy = scratch->matrix.words.rotation_row2_xy;
            object->matrix.words.rotation_row2_z_pad = scratch->matrix.words.rotation_row2_z_pad;
            object->matrix.words.translation_x = scratch->matrix.words.translation_x;
            object->matrix.words.translation_y = scratch->matrix.words.translation_y;
            object->matrix.words.translation_z = scratch->matrix.words.translation_z;

            scratch->translation.vx = object->offset_x;
            scratch->translation.vy = object->offset_y;
            scratch->translation.vz = object->offset_z;
            TransMatrix(work_matrix, translation);
            RotMatrix(object_render_rotation_angles, work_matrix);
            CompMatrix(matrix, work_matrix, matrix);
            SetRotMatrix(matrix);
            SetTransMatrix(matrix);
        } else {
            TransMatrix(matrix, &object->translation_x);
            RotMatrix(&object->rotation_x, matrix);
            ScaleMatrix(matrix, &scratch->input);
            /* The eight cached words are the packed rotation and translation of a MATRIX. */
            CompMatrix(&object->parent->matrix.transform, matrix, matrix);

            object->matrix.words.rotation_row0_xy = scratch->matrix.words.rotation_row0_xy;
            object->matrix.words.rotation_row0_z_row1_x = scratch->matrix.words.rotation_row0_z_row1_x;
            object->matrix.words.rotation_row1_yz = scratch->matrix.words.rotation_row1_yz;
            object->matrix.words.rotation_row2_xy = scratch->matrix.words.rotation_row2_xy;
            object->matrix.words.rotation_row2_z_pad = scratch->matrix.words.rotation_row2_z_pad;
            object->matrix.words.translation_x = scratch->matrix.words.translation_x;
            object->matrix.words.translation_y = scratch->matrix.words.translation_y;
            object->matrix.words.translation_z = scratch->matrix.words.translation_z;

            scratch->translation.vx = object->offset_x;
            scratch->translation.vy = object->offset_y;
            scratch->translation.vz = object->offset_z;
            TransMatrix(work_matrix, &scratch->translation);
            RotMatrix(object_render_rotation_angles, work_matrix);
            CompMatrix(matrix, work_matrix, matrix);
            SetRotMatrix(matrix);
            SetTransMatrix(matrix);
        }

        while (part != NULL) {
            primitive = scratch->packet_cursor;
            scratch->packet_cursor = primitive + 1;

            left_u = part->data.texture.u0;
            top_v = part->data.texture.v0;
            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;
            if (left_u + part->data.texture.width >= 0x100) {
                scratch->uv_u_extent--;
            }
            if (top_v + part->data.texture.height >= 0x100) {
                scratch->uv_v_extent--;
            }

            if ((part->flags ^ scratch->context_flags) & SPRITE_PART_FLIP_X) {
                coord = -((s16)(part->offset_x << 1));
                scratch->vertices[0].vx = scratch->vertices[2].vx = coord;
                coord -= (u16)scratch->uv_u_extent;
            } else {
                coord = (s16)(part->offset_x << 1);
                scratch->vertices[0].vx = scratch->vertices[2].vx = coord;
                coord += (u16)scratch->uv_u_extent;
            }
            scratch->vertices[1].vx = scratch->vertices[3].vx = coord;

            if ((part->flags ^ scratch->context_flags) & SPRITE_PART_FLIP_Y) {
                coord = -((s16)(part->offset_y << 1));
                scratch->vertices[0].vy = scratch->vertices[1].vy = coord;
                coord -= (u16)scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = coord;
            } else {
                coord = (s16)(part->offset_y << 1);
                scratch->vertices[0].vy = scratch->vertices[1].vy = coord;
                coord += (u16)scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = coord;
            }

            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1],
                          &scratch->vertices[2], &scratch->vertices[3],
                          (s32 *)&scratch->projected_vertices[0], (s32 *)&scratch->projected_vertices[1],
                          (s32 *)&scratch->projected_vertices[2], (s32 *)&scratch->projected_vertices[3],
                          &scratch->depth_cue, &scratch->gte_flag);

            visible = 0;
            if ((u16)(scratch->projected_vertices[0].x + 0x20) < 0x181U) {
                visible = (u16)(scratch->projected_vertices[0].y + 0x20) < 0x121U;
            }
            corner_visible = 0;
            if ((u16)(scratch->projected_vertices[1].x + 0x20) < 0x181U) {
                corner_visible = (u16)(scratch->projected_vertices[1].y + 0x20) < 0x121U;
            }
            third_visible = 0;
            visible |= corner_visible;
            if ((u16)(scratch->projected_vertices[2].x + 0x20) < 0x181U) {
                third_visible = (u16)(scratch->projected_vertices[2].y + 0x20) < 0x121U;
            }
            corner_visible = 0;
            visible_corners = visible | third_visible;
            if ((u16)(scratch->projected_vertices[3].x + 0x20) < 0x181U) {
                corner_visible = (u16)(scratch->projected_vertices[3].y + 0x20) < 0x121U;
            }

            if ((visible_corners | corner_visible) != 0) {
                /* BYTES: x and y are copied as one word; copied as members they are two halfword stores. */
                *(s32 *)&primitive->x0 = *(s32 *)&scratch->projected_vertices[0];
                /* BYTES: x and y are copied as one word; copied as members they are two halfword stores. */
                *(s32 *)&primitive->x1 = *(s32 *)&scratch->projected_vertices[1];
                /* BYTES: x and y are copied as one word; copied as members they are two halfword stores. */
                *(s32 *)&primitive->x2 = *(s32 *)&scratch->projected_vertices[2];
                /* BYTES: x and y are copied as one word; copied as members they are two halfword stores. */
                *(s32 *)&primitive->x3 = *(s32 *)&scratch->projected_vertices[3];
                primitive->tag.len = GPU_POLY_FT4_LENGTH;
                context->flags &= ~SPRITE_OFFSCREEN;

                sum_u = scratch->uv_u_extent + scratch->uv_u_start;
                scratch->uv_u_extent = sum_u;
                if (sum_u & 0x100) {
                    scratch->uv_u_extent = sum_u - 1;
                }
                sum_v = scratch->uv_v_extent + scratch->uv_v_start;
                scratch->uv_v_extent = sum_v;
                if (sum_v & 0x100) {
                    scratch->uv_v_extent = sum_v - 1;
                }

                scratch->uv_v_extent <<= 8;
                scratch->uv_v_start <<= 8;
                primitive->tex0.word = scratch->uv_v_start + scratch->uv_u_start + ((context->clut != 0 ? context->clut : part->clut) << 16);

                primitive->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
                if (context->tpage_abr != 0) {
                    primitive->tex1.halves.attr = context->tpage_abr + (part->tpage & ~BLEND_MASK);
                } else {
                    primitive->tex1.halves.attr = part->tpage;
                }
                primitive->tex2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
                primitive->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;

                if (primitive->x0 > primitive->x3) {
                    primitive->tex1.bytes.u--;
                    primitive->tex3.bytes.u--;
                }
                if (primitive->y0 > primitive->y3) {
                    primitive->tex2.bytes.v--;
                    primitive->tex3.bytes.v--;
                }
                if (scratch->input.vx >= 0x1800) {
                    primitive->tex1.bytes.u--;
                    primitive->tex3.bytes.u--;
                }
                if (scratch->input.vy >= 0x1800) {
                    primitive->tex2.bytes.v--;
                    primitive->tex3.bytes.v--;
                }

                context->color.c.code = part->code;
                if (scratch->context_flags & SPRITE_SET_SEMI_TRANS) {
                    if (scratch->context_flags & SPRITE_SEMI_TRANS) {
                        context->color.c.code |= GPU_CODE_SEMI_TRANS;
                    } else {
                        context->color.c.code &= ~GPU_CODE_SEMI_TRANS;
                    }
                }
                if (scratch->context_flags & SPRITE_SHADE_TEXTURE) {
                    context->color.c.code &= ~GPU_CODE_RAW_TEXTURE;
                } else {
                    context->color.c.code |= GPU_CODE_RAW_TEXTURE;
                }

                primitive->color.word = context->color.word;
                AddPrim(&scratch->ordering_table[scratch->ordering_depth], primitive);
            } else {
                context->flags |= SPRITE_OFFSCREEN;
            }

            if ((s8)part->flags < 0) {
                break;
            }
            part++;
        }

        work->draw_buffer->packetCursor = scratch->packet_cursor;
        if (callback != 0) {
            callback(node);
        }
        scratch->packet_cursor = work->draw_buffer->packetCursor;

        next_node = NODE_HEADER(node)->chain_next;
        if (next_node == NULL) {
            break;
        }
        node = NODE_BODY(next_node);
        transform = next_node->position;
        context = next_node->sprite;
    }

    PopMatrix();
    work->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}
