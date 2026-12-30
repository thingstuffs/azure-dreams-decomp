/* The sprite display cancel switch and the drawing of linked sprite models with their transforms. */
#include "engine/object/linked_sprite_display.h"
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

/* Stores the supplied object_render_cancel_switch and returns the stored value. */
s32 obj_disp23_cancel_sw_set(s32 cancel_switch) {
    object_render_cancel_switch = cancel_switch;
    return cancel_switch;
}

/* Save the world transform for children before composing the view. */
#define SET_LINKED_VIEW(model, work_area, world, view, offset_ptr) { \
    (model)->matrix.words.rotation_row0_xy = (work_area)->matrix.words.rotation_row0_xy; \
    (model)->matrix.words.rotation_row0_z_row1_x = (work_area)->matrix.words.rotation_row0_z_row1_x; \
    (model)->matrix.words.rotation_row1_yz = (work_area)->matrix.words.rotation_row1_yz; \
    (model)->matrix.words.rotation_row2_xy = (work_area)->matrix.words.rotation_row2_xy; \
    (model)->matrix.words.rotation_row2_z_pad = (work_area)->matrix.words.rotation_row2_z_pad; \
    (model)->matrix.words.translation_x = (work_area)->matrix.words.translation_x; \
    (model)->matrix.words.translation_y = (work_area)->matrix.words.translation_y; \
    (model)->matrix.words.translation_z = (work_area)->matrix.words.translation_z; \
    (work_area)->translation.vx = (model)->offset.vx; \
    (work_area)->translation.vy = (model)->offset.vy; \
    (work_area)->translation.vz = (model)->offset.vz; \
    TransMatrix((view), (offset_ptr)); \
    RotMatrix(&object_render_rotation_angles, (view)); \
    CompMatrix((world), (view), (world)); \
    SetRotMatrix((world)); \
    SetTransMatrix((world)); \
}

/* The projected halves wrap at 16 bits. Allow a 32-pixel margin on every side. */
#define CHECK_LINKED_CORNER(result, point) { \
    if ((u16)((point).x + 0x20) < 0x181U) { \
        (result) = (u16)((point).y + 0x20) < 0x121U; \
    } \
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
    SpriteFrameState *current_sprite;
    WindowModel *model;
    SpritePartCommand *part;
    SpriteQuadPacket *primitive;
    GpuContext *render_state;
    GameWork *game_work;
    ObjectNodeHeader *next_node;
    MATRIX *matrix;
    VECTOR *translation;
    MATRIX *offset_matrix;
    DRAW_DESC *node; /* the bodies without an extra drawer keep the room of its two rectangles unused */
    void (*callback)(struct WindowDrawDescriptor *);
    u8 left_u;
    u8 top_v;
    s32 coord;
    s32 third_visible;
    s32 corner_visible;
    s32 sprite_flags;
    SpriteQuadPacket *prim_cursor;
    s32 visible;
    s32 any_first_three;

    node = first_node;
    transform = first_transform;
    current_sprite = sprite;

    game_work = &g_game_work;
    scratch = LINKED_SPRITE_SCRATCH;
    if (object_render_cancel_switch != 0) {
        return 0;
    }

    matrix = &scratch->matrix.transform;
    translation = &scratch->translation;
    offset_matrix = &scratch->work_matrix;

    render_state = g_game_work.draw_buffer;
    prim_cursor = render_state->packetCursor;
    scratch->ordering_table = render_state->orderTag;
    scratch->scale.vz = ONE;
    scratch->translation.vz = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    scratch->packet_cursor = prim_cursor;
    PushMatrix();

    while (1) {
        model = node->render.model;
        callback = node->render.draw_callback;
        scratch->ordering_depth = model->ordering_depth;
        sprite_flags = current_sprite->flags;
        part = current_sprite->source;
        scratch->context_flags = sprite_flags;
        scratch->scale.vx = model->scale.vx;
        scratch->scale.vy = model->scale.vy;
        scratch->scale.vz = model->scale.vz;

        if (model->parent == NULL) {
            scratch->translation.vx = transform->x.w.i;
            scratch->translation.vy = transform->y.w.i;
            scratch->translation.vz = transform->z.w.i;
            TransMatrix(matrix, translation);
            RotMatrix(&model->rotation, matrix);
            ScaleMatrix(matrix, &scratch->scale);

            SET_LINKED_VIEW(model, scratch, matrix, offset_matrix, translation);
        } else {
            TransMatrix(matrix, &model->translation);
            RotMatrix(&model->rotation, matrix);
            ScaleMatrix(matrix, &scratch->scale);
            CompMatrix(&model->parent->matrix.transform, matrix, matrix);

            SET_LINKED_VIEW(model, scratch, matrix, offset_matrix, &scratch->translation);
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
            if (left_u + part->data.texture.width >= SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_u_extent--;
            }
            if (top_v + part->data.texture.height >= SPRITE_UV_OVERFLOW_BIT) {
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
                          &scratch->projected_vertices[0].corner.word, &scratch->projected_vertices[1].corner.word,
                          &scratch->projected_vertices[2].corner.word, &scratch->projected_vertices[3].corner.word,
                          &scratch->depth_cue, &scratch->gte_flag);

            visible = 0;
            CHECK_LINKED_CORNER(visible, scratch->projected_vertices[0].corner.point);
            corner_visible = 0;
            CHECK_LINKED_CORNER(corner_visible, scratch->projected_vertices[1].corner.point);
            third_visible = 0;
            visible |= corner_visible;
            CHECK_LINKED_CORNER(third_visible, scratch->projected_vertices[2].corner.point);
            corner_visible = 0;
            any_first_three = visible | third_visible;
            CHECK_LINKED_CORNER(corner_visible, scratch->projected_vertices[3].corner.point);

            if ((any_first_three | corner_visible) != 0) {
                primitive->xy0.word = scratch->projected_vertices[0].corner.word;
                primitive->xy1.word = scratch->projected_vertices[1].corner.word;
                primitive->xy2.word = scratch->projected_vertices[2].corner.word;
                primitive->xy3.word = scratch->projected_vertices[3].corner.word;
                primitive->tag.len = GPU_POLY_FT4_LENGTH;
                current_sprite->flags &= ~SPRITE_OFFSCREEN;

                scratch->uv_u_extent += scratch->uv_u_start;
                if (scratch->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                    scratch->uv_u_extent--;
                }
                scratch->uv_v_extent += scratch->uv_v_start;
                if (scratch->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                    scratch->uv_v_extent--;
                }

                scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
                scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                primitive->tex0.word = scratch->uv_v_start + scratch->uv_u_start +
                                       ((current_sprite->clut != 0 ? current_sprite->clut : part->clut) << 16);

                primitive->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
                if (current_sprite->tpage_abr != 0) {
                    primitive->tex1.halves.attr = current_sprite->tpage_abr + (part->tpage & ~BLEND_MASK);
                } else {
                    primitive->tex1.halves.attr = part->tpage;
                }
                primitive->tex2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
                primitive->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;

                if (primitive->xy0.parts.x > primitive->xy3.parts.x) {
                    primitive->tex1.bytes.u--;
                    primitive->tex3.bytes.u--;
                }
                if (primitive->xy0.parts.y > primitive->xy3.parts.y) {
                    primitive->tex2.bytes.v--;
                    primitive->tex3.bytes.v--;
                }
                if (scratch->scale.vx >= SPRITE_UV_TRIM_SCALE) {
                    primitive->tex1.bytes.u--;
                    primitive->tex3.bytes.u--;
                }
                if (scratch->scale.vy >= SPRITE_UV_TRIM_SCALE) {
                    primitive->tex2.bytes.v--;
                    primitive->tex3.bytes.v--;
                }

                current_sprite->color.c.cd = part->code;
                if (scratch->context_flags & SPRITE_SET_SEMI_TRANS) {
                    if (scratch->context_flags & SPRITE_SEMI_TRANS) {
                        current_sprite->color.c.cd |= GPU_CODE_SEMI_TRANS;
                    } else {
                        current_sprite->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
                    }
                }
                if (scratch->context_flags & SPRITE_SHADE_TEXTURE) {
                    current_sprite->color.c.cd &= ~GPU_CODE_RAW_TEXTURE;
                } else {
                    current_sprite->color.c.cd |= GPU_CODE_RAW_TEXTURE;
                }

                primitive->color.word = current_sprite->color.word;
                AddPrim(&scratch->ordering_table[scratch->ordering_depth], primitive);
            } else {
                current_sprite->flags |= SPRITE_OFFSCREEN;
            }

            if ((s8)part->flags < 0) {
                break;
            }
            part++;
        }

        game_work->draw_buffer->packetCursor = scratch->packet_cursor;
        if (callback != NULL) {
            callback(node);
        }
        scratch->packet_cursor = game_work->draw_buffer->packetCursor;

        next_node = NODE_HEADER(node)->chain_next;
        if (next_node == NULL) {
            break;
        }
        node = NODE_BODY(next_node);
        transform = next_node->position;
        current_sprite = next_node->sprite;
    }

    PopMatrix();
    game_work->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}
