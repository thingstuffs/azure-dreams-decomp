/* Sprite display cancellation flags and per-node transform, draw and update dispatch. */
#include "slus/gp_shared_8099c.h"
#include "engine/object.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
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
s32 draw_linked_sprite_nodes(WindowRenderPrefix *first_node, ObjectPosition *first_transform, SpriteFrameState *sprite) {
    SpriteLinkedScratch *scratch;
    ObjectPosition *transform;
    SpriteFrameState *context;
    WindowModel *object;
    SpritePartCommand *part;
    POLY_FT4 *primitive;
    GpuContext *render_state;
    GameWork *work;
    ObjectNodeHeader *next_node;
    void *matrix;
    void *translation;
    void *work_matrix;
    WindowRenderPrefix *node;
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

    matrix = &scratch->matrix.rotation_row0_xy;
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
        object = node->model;
        callback = node->draw_callback;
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

            object->matrix.rotation_row0_xy = scratch->matrix.rotation_row0_xy;
            object->matrix.rotation_row0_z_row1_x = scratch->matrix.rotation_row0_z_row1_x;
            object->matrix.rotation_row1_yz = scratch->matrix.rotation_row1_yz;
            object->matrix.rotation_row2_xy = scratch->matrix.rotation_row2_xy;
            object->matrix.rotation_row2_z_pad = scratch->matrix.rotation_row2_z_pad;
            object->matrix.translation_x = scratch->matrix.translation_x;
            object->matrix.translation_y = scratch->matrix.translation_y;
            object->matrix.translation_z = scratch->matrix.translation_z;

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
            CompMatrix((MATRIX *)&object->parent->matrix, matrix, matrix);

            object->matrix.rotation_row0_xy = scratch->matrix.rotation_row0_xy;
            object->matrix.rotation_row0_z_row1_x = scratch->matrix.rotation_row0_z_row1_x;
            object->matrix.rotation_row1_yz = scratch->matrix.rotation_row1_yz;
            object->matrix.rotation_row2_xy = scratch->matrix.rotation_row2_xy;
            object->matrix.rotation_row2_z_pad = scratch->matrix.rotation_row2_z_pad;
            object->matrix.translation_x = scratch->matrix.translation_x;
            object->matrix.translation_y = scratch->matrix.translation_y;
            object->matrix.translation_z = scratch->matrix.translation_z;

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

            if ((part->flags ^ scratch->context_flags) & 1) {
                coord = -((s16)(part->offset_x << 1));
                scratch->vertices[0].vx = scratch->vertices[2].vx = coord;
                coord -= (u16)scratch->uv_u_extent;
            } else {
                coord = (s16)(part->offset_x << 1);
                scratch->vertices[0].vx = scratch->vertices[2].vx = coord;
                coord += (u16)scratch->uv_u_extent;
            }
            scratch->vertices[1].vx = scratch->vertices[3].vx = coord;

            if ((part->flags ^ scratch->context_flags) & 2) {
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
                /* BYTES: projected XY pair 0 as one packet word. */
                *(s32 *)&primitive->x0 = *(s32 *)&scratch->projected_vertices[0];
                /* BYTES: projected XY pair 1 as one packet word. */
                *(s32 *)&primitive->x1 = *(s32 *)&scratch->projected_vertices[1];
                /* BYTES: projected XY pair 2 as one packet word. */
                *(s32 *)&primitive->x2 = *(s32 *)&scratch->projected_vertices[2];
                /* BYTES: projected XY pair 3 as one packet word. */
                *(s32 *)&primitive->x3 = *(s32 *)&scratch->projected_vertices[3];
                setlen(primitive, 9);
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
                /* BYTES: packed UV+CLUT word store into POLY_FT4. */
                *(s32 *)&primitive->u0 = scratch->uv_v_start + scratch->uv_u_start + ((context->clut != 0 ? context->clut : part->clut) << 16);

                /* BYTES: packed UV halfword store into POLY_FT4. */
                *(u16 *)&primitive->u1 = scratch->uv_v_start + scratch->uv_u_extent;
                if (context->tpage_abr != 0) {
                    primitive->tpage = context->tpage_abr + (part->tpage & 0xFF9F);
                } else {
                    primitive->tpage = part->tpage;
                }
                /* BYTES: packed UV halfword store into POLY_FT4. */
                *(u16 *)&primitive->u2 = scratch->uv_v_extent + scratch->uv_u_start;
                /* BYTES: packed UV halfword store into POLY_FT4. */
                *(u16 *)&primitive->u3 = scratch->uv_v_extent + scratch->uv_u_extent;

                if (primitive->x0 > primitive->x3) {
                    primitive->u1--;
                    primitive->u3--;
                }
                if (primitive->y0 > primitive->y3) {
                    primitive->v2--;
                    primitive->v3--;
                }
                if (scratch->input.vx >= 0x1800) {
                    primitive->u1--;
                    primitive->u3--;
                }
                if (scratch->input.vy >= 0x1800) {
                    primitive->v2--;
                    primitive->v3--;
                }

                context->color.c.code = part->code;
                if (scratch->context_flags & 8) {
                    if (scratch->context_flags & 4) {
                        context->color.c.code |= 2;
                    } else {
                        context->color.c.code &= ~2;
                    }
                }
                if (scratch->context_flags & 0x10) {
                    context->color.c.code &= ~1;
                } else {
                    context->color.c.code |= 1;
                }

                /* BYTES: packed RGB+code word store into POLY_FT4. */
                *(s32 *)&primitive->r0 = context->color.word;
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
            /* Only nodes with a draw descriptor install this callback. */
            callback((struct WindowDrawDescriptor *)node);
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
