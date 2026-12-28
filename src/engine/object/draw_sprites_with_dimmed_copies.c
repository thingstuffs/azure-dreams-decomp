#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "engine/object.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "shared/vector.h"
#include "slus/data.h"
#include "shared/sprite_part_command.h"
#include "sdk/libgpu_packets.h"



/* Renders linked textured sprites with dimmed offset copies near the screen center. */
s32 draw_sprites_with_dimmed_copies(u8 *node_data, ObjectPosition *position, SpriteFrameState *render_state)
{
    SpriteLinkedScratch *scratch;
    MATRIX *fixed_matrix;
    MATRIX *composed_matrix;
    s32 base_x;
    s32 center_x;
    s16 center_y;
    s16 base_y;
    s32 copies;
    s32 copy_index;
    s32 sin_x;
    s32 sin_y;
    s32 scaled_depth;
    s32 depth_value;
    s32 product_x;
    s32 product_y;
    s16 *amplitude_base;
    s16 *amplitude;
    SpritePartCommand *record;
    SpriteQuadPacket *prim;
    s32 scale;
    s32 abs_offset;
    s16 sx;
    s16 sy;
    s16 ex;
    s16 ey;
    s32 screen_coord;
    s32 v_end_bits;
    s32 v_start_bits;
    u16 texture_page;
    u16 texture_bias;
    s32 packed_uv;
    u8 draw_code;
    ObjectNodeHeader *next_node;
    MATRIX *copy_matrix_a;
    MATRIX *copy_matrix_b;
    GpuContext **render_pools;
    GpuContext *render_pool;
    u8 *next_prim;
    scratch = LINKED_SPRITE_SCRATCH;
    render_pool = g_game_work.draw_buffer;
    next_prim = render_pool->packetCursor;
    scratch->ordering_table = &render_pool->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->work_matrix.t[2] = 0;
    scratch->packet_cursor = next_prim;
    render_pools = &g_game_work.draw_buffer;
    fixed_matrix = &scratch->work_matrix;
    do {
        copy_matrix_a = &sprite_fixed_transform_matrix;
        copy_matrix_b = &effect_view_matrix;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->ordering_depth = RotTransPers(&scratch->position, &scratch->screen_origin.word, &scratch->depth_cue, &scratch->gte_flag);
        render_state->flags |= SPRITE_OFFSCREEN;
        /* sprite_scaled_depth_word aliases sprite_projection_matrix.t[2]. */
        sprite_scaled_depth_word[0] = (scaled_depth = scratch->ordering_depth << 2);
        copy_matrix_b->t[2] = scaled_depth;
        copy_matrix_a->t[2] = scaled_depth;
        /* read through a plain s16 pointer, because a member read moves ahead of the matrix stores above */
        depth_value = scratch->ordering_depth - *&render_state->depth_bias;
        scratch->ordering_depth = depth_value;
        if ((u32) depth_value < GPU_ORDER_DEPTH_COUNT) {
            copies = 1;
            do {
                PushMatrix();
                center_x = scratch->screen_origin.point.x - 0xA0;
                center_y = scratch->screen_origin.point.y - 0x78;
                scratch->screen_origin.point.x = center_x;
            } while (0);
            base_x = center_x;
            abs_offset = abs((s16)base_x);
            scratch->screen_origin.point.y = center_y;
            base_y = center_y;
            if (abs_offset < 0x330) {
                abs_offset = center_y;
                if (abs_offset < 0) {
                    abs_offset = -abs_offset;
                }
                if (abs_offset < 0x330) {
                    copies = 5;
                }
            }
            copy_index = 0;
            if (copies != 0) {
                do {
                    if (copy_index != 0) {
                        scratch->ordering_depth = 10;
                        sin_x = rsin(ratan2((s16) base_x, 0x200));
                        amplitude_base = sprite_copy_offset_amplitudes;
                        amplitude = amplitude_base + copy_index;
                        product_x = (*amplitude) * sin_x;
                        scratch->screen_origin.point.x = base_x - (product_x / 4096);
                        sin_y = rsin(ratan2(base_y, 0x200));
                        product_y = (*amplitude) * sin_y;
                        scratch->screen_origin.point.y = base_y - (product_y / 4096);
                    }

                    scratch->work_angles.vx = render_state->angle_x;
                    scratch->work_angles.vy = render_state->angle_y;
                    scratch->work_angles.vz = render_state->angle_z;
                    scale = render_state->offset_x;
                    scratch->work_matrix.t[0] = scale;
                    scratch->sprite_offset.vx = scale;
                    scale = render_state->offset_y;
                    scratch->work_matrix.t[1] = scale;
                    scratch->sprite_offset.vy = scale;
                    RotMatrix(&scratch->work_angles, fixed_matrix);
                    if (copy_index != 0) {
                        if (sprite_transform_copy_flags[copy_index] != 0) {
                            CompMatrix(&sprite_fixed_transform_matrix, fixed_matrix, &scratch->matrix.transform);
                        }
                        else {
                            CompMatrix(&effect_view_matrix, fixed_matrix, &scratch->matrix.transform);
                        }
                    }
                    else {
                        CompMatrix(&sprite_projection_matrix, fixed_matrix, &scratch->matrix.transform);
                    }
                    composed_matrix = &scratch->matrix.transform;
                    SetTransMatrix(composed_matrix);
                    SetRotMatrix(composed_matrix);
                    record = render_state->source;
                    scratch->context_flags = render_state->flags;
                    for (;;) {
                        if (!(record->flags & SPRITE_PART_CALLBACK)) {
                            prim = scratch->packet_cursor;
                            scratch->packet_cursor = prim + 1;
                            scratch->uv_u_start = record->data.texture.u0;
                            scratch->uv_v_start = record->data.texture.v0;
                            scratch->uv_u_extent = record->data.texture.width;
                            scratch->uv_v_extent = record->data.texture.height;
                            if ((record->flags ^ scratch->context_flags) & SPRITE_PART_FLIP_X) {
                                sx = (-record->offset_x) - scratch->sprite_offset.vx;
                                scratch->vertices[0].vx = scratch->vertices[2].vx = sx;
                                ex = sx - scratch->uv_u_extent;
                                scratch->vertices[1].vx = scratch->vertices[3].vx = ex;
                            }
                            else {
                                sx = record->offset_x - scratch->sprite_offset.vx;
                                scratch->vertices[0].vx = scratch->vertices[2].vx = sx;
                                ex = sx + scratch->uv_u_extent;
                                scratch->vertices[1].vx = scratch->vertices[3].vx = ex;
                            }
                            if ((record->flags ^ scratch->context_flags) & SPRITE_PART_FLIP_Y) {
                                sy = (-record->offset_y) - scratch->sprite_offset.vy;
                                scratch->vertices[0].vy = scratch->vertices[1].vy = sy;
                                ey = sy - scratch->uv_v_extent;
                                scratch->vertices[2].vy = scratch->vertices[3].vy = ey;
                            }
                            else {
                                sy = record->offset_y - scratch->sprite_offset.vy;
                                scratch->vertices[0].vy = scratch->vertices[1].vy = sy;
                                ey = sy + scratch->uv_v_extent;
                                scratch->vertices[2].vy = scratch->vertices[3].vy = ey;
                            }
                            scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz =
                                scratch->vertices[3].vz = 0;
                            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3], &scratch->screen[0].word,
                                &scratch->screen[1].word, &scratch->screen[2].word, &scratch->screen[3].word, &scratch->depth_cue, &scratch->gte_flag);
                            screen_coord = scratch->screen[0].point.x;
                            screen_coord += scratch->screen_origin.point.x;
                            prim->xy0.parts.x = screen_coord;
                            screen_coord = scratch->screen[0].point.y;
                            screen_coord += scratch->screen_origin.point.y;
                            prim->xy0.parts.y = screen_coord;
                            screen_coord = scratch->screen[1].point.x;
                            screen_coord += scratch->screen_origin.point.x;
                            prim->xy1.parts.x = screen_coord;
                            screen_coord = scratch->screen[1].point.y;
                            screen_coord += scratch->screen_origin.point.y;
                            prim->xy1.parts.y = screen_coord;
                            screen_coord = scratch->screen[2].point.x;
                            screen_coord += scratch->screen_origin.point.x;
                            prim->xy2.parts.x = screen_coord;
                            screen_coord = scratch->screen[2].point.y;
                            screen_coord += scratch->screen_origin.point.y;
                            prim->xy2.parts.y = screen_coord;
                            prim->xy3.parts.x = (scratch->screen[3].point.x) + scratch->screen_origin.point.x;
                            prim->xy3.parts.y = (scratch->screen[3].point.y) + scratch->screen_origin.point.y;
                            if (SPRITE_ON_SCREEN(prim->xy0.parts.x, prim->xy0.parts.y) |
                                SPRITE_ON_SCREEN(prim->xy1.parts.x, prim->xy1.parts.y) |
                                SPRITE_ON_SCREEN(prim->xy2.parts.x, prim->xy2.parts.y) |
                                SPRITE_ON_SCREEN(prim->xy3.parts.x, prim->xy3.parts.y)) {
                                prim->tag.len = GPU_POLY_FT4_LENGTH;
                                render_state->flags &= ~SPRITE_OFFSCREEN;
                                scratch->uv_u_extent += scratch->uv_u_start;
                                if (scratch->uv_u_extent & 0x100) {
                                    scratch->uv_u_extent--;
                                }
                                scratch->uv_v_extent += scratch->uv_v_start;
                                if (scratch->uv_v_extent & 0x100) {
                                    scratch->uv_v_extent--;
                                }
                                v_end_bits = scratch->uv_v_extent << 8;
                                v_start_bits = scratch->uv_v_start << 8;
                                scratch->uv_v_extent = v_end_bits;
                                scratch->uv_v_start = v_start_bits;
                                prim->tex0.word = (v_start_bits + scratch->uv_u_start)
                                + ((render_state->clut + record->clut) << 16);
                                if (copy_index != 0) {
                                    packed_uv = (u16)scratch->uv_v_start;
                                    packed_uv += (u16)scratch->uv_u_extent;
                                    prim->tex1.halves.uv = packed_uv;
                                    texture_bias = render_state->tpage_abr;
                                    if (texture_bias != 0) {
                                        texture_page = (texture_bias + (record->tpage & ~BLEND_MASK)) | BLEND_ADD;
                                    }
                                    else {
                                        texture_page = record->tpage | 0x20;
                                    }
                                }
                                else {
                                    packed_uv = (u16)scratch->uv_v_start;
                                    packed_uv += (u16)scratch->uv_u_extent;
                                    prim->tex1.halves.uv = packed_uv;
                                    texture_bias = render_state->tpage_abr;
                                    if (texture_bias != 0) {
                                        texture_page = texture_bias + (record->tpage & ~BLEND_MASK);
                                    }
                                    else {
                                        texture_page = record->tpage;
                                    }
                                }
                                prim->tex1.halves.attr = texture_page;
                                packed_uv = (u16)scratch->uv_v_extent;
                                packed_uv += (u16)scratch->uv_u_start;
                                prim->tex2.halves.uv = packed_uv;
                                prim->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;
                                if (prim->xy0.parts.x > prim->xy3.parts.x) {
                                    prim->tex1.bytes.u--;
                                    prim->tex3.bytes.u--;
                                }
                                if (prim->xy0.parts.y > prim->xy3.parts.y) {
                                    prim->tex2.bytes.v--;
                                    prim->tex3.bytes.v--;
                                }
                                draw_code = record->code;
                                render_state->color.c.code = draw_code;
                                if (copy_index != 0) {
                                    render_state->color.c.code = draw_code | GPU_CODE_SEMI_TRANS;
                                }
                                else if (scratch->context_flags & SPRITE_SET_SEMI_TRANS) {
                                    if (scratch->context_flags & SPRITE_SEMI_TRANS) {
                                        render_state->color.c.code = draw_code | GPU_CODE_SEMI_TRANS;
                                    }
                                    else {
                                        render_state->color.c.code = draw_code & ~GPU_CODE_SEMI_TRANS;
                                    }
                                }
                                if (scratch->context_flags & SPRITE_SHADE_TEXTURE) {
                                    render_state->color.c.code &= ~GPU_CODE_RAW_TEXTURE;
                                }
                                else {
                                    render_state->color.c.code |= GPU_CODE_RAW_TEXTURE;
                                }
                                prim->color.word = render_state->color.word;
                                if (copy_index != 0) {
                                    prim->color.c.r >>= 2;
                                    prim->color.c.g >>= 2;
                                    prim->color.c.b >>= 2;
                                }
                                AddPrim(scratch->ordering_table + scratch->ordering_depth, prim);
                            }
                        }

                        if ((s8) record->flags < 0) {
                            break;
                        }
                        record++;
                    }
                    copy_index++;
                } while (copy_index < copies);
            }
            PopMatrix();
        }
        next_node = NODE_HEADER(node_data)->chain_next;
        if (next_node != 0) {
            node_data = NODE_BODY(next_node);
            position = next_node->position;
            render_state = next_node->sprite;
        }
    }
    while (next_node != 0);
    render_pools[0]->packetCursor = scratch->packet_cursor;
    return 0;
}
