#include "shared/gpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/particle.h"
#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/shaded_quad_scratch.h"

#include "sdk/libgte_matrix.h"
#include "engine/graphics/sprite_scratch.h"

/* Transform a textured quad and add it to the ordering table if visible. */
void draw_gouraud_textured_ribbon_quad(RibbonSegmentBody *quad, ObjectPosition *position,
                                       SpriteFrameState *render_state, s16 depth_bias) {
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GpuContext *draw_context;
    ShadedSpriteQuadPacket *packet;
    SpritePartTexture *texture;
    s32 ot_index;
    u16 render_flags;
    u8 primitive_code;
    MATRIX view_matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_state->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = render_state->angle_x;
    scratch->angles.vz = render_state->angle_z;
    scratch->angles.vy = render_state->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&view_matrix);
    CompMatrix(&view_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = render_state->source;
    scratch->render_flags = render_state->flags;
    scratch->uv_u_start = texture->rect.u0;
    scratch->uv_v_start = texture->rect.v0;
    scratch->uv_u_extent = texture->rect.width;
    scratch->uv_v_extent = texture->rect.height;
    draw_context = g_game_work.draw_buffer;
    packet = draw_context->packetCursor;
    draw_context->packetCursor = packet + 1;

    scratch->vertices[0].vx = quad->vertices[0][0];
    scratch->vertices[1].vx = quad->vertices[1][0];
    scratch->vertices[2].vx = quad->vertices[2][0];
    scratch->vertices[3].vx = quad->vertices[3][0];
    scratch->vertices[0].vy = quad->vertices[0][1];
    scratch->vertices[1].vy = quad->vertices[1][1];
    scratch->vertices[2].vy = quad->vertices[2][1];
    scratch->vertices[3].vy = quad->vertices[3][1];
    scratch->vertices[0].vz = quad->vertices[0][2];
    scratch->vertices[1].vz = quad->vertices[1][2];
    scratch->vertices[2].vz = quad->vertices[2][2];
    scratch->vertices[3].vz = quad->vertices[3][2];

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                           (s32 *)&packet->x0, (s32 *)&packet->x1, (s32 *)&packet->x2, (s32 *)&packet->x3,
                           &scratch->depth_cue, &scratch->gte_flag) -
               depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
            SPRITE_ON_SCREEN(packet->x1, packet->y1) |
            SPRITE_ON_SCREEN(packet->x2, packet->y2) |
            SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
            render_state->flags &= ~SPRITE_OFFSCREEN;

            scratch->uv_u_extent += scratch->uv_u_start;
            if (scratch->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_u_extent--;
            }
            scratch->uv_v_extent += scratch->uv_v_start;
            if (scratch->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_v_extent--;
            }
            scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
            scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;

            if (render_state->clut) {
                if (scratch->render_flags & SPRITE_OWN_CLUT) {
                    packet->tex0.halves.attr = render_state->clut;
                } else {
                    packet->tex0.halves.attr = render_state->clut + texture->clut;
                }
            } else {
                packet->tex0.halves.attr = texture->clut;
            }

            packet->tex0.halves.uv = scratch->uv_v_start +
                                     scratch->uv_u_start;
            packet->tex1.halves.uv = scratch->uv_v_start +
                                     scratch->uv_u_extent;

            if (render_state->tpage_abr) {
                packet->tex1.halves.attr = render_state->tpage_abr + (texture->tpage & (0xFFFF & ~BLEND_MASK));
            } else {
                packet->tex1.halves.attr = texture->tpage;
            }

            packet->tex2.halves.uv = scratch->uv_v_extent +
                                     scratch->uv_u_start;
            packet->tex3.halves.uv = scratch->uv_v_extent +
                                     scratch->uv_u_extent;

            if (packet->x0 > packet->x3) {
                packet->tex1.bytes.u--;
                packet->tex3.bytes.u--;
            }
            if (packet->y0 > packet->y3) {
                packet->tex2.bytes.v--;
                packet->tex3.bytes.v--;
            }

            packet->color0 = quad->colors[0];
            packet->color1 = quad->colors[1];
            packet->color2 = quad->colors[2];
            packet->color3 = quad->colors[3];

            SetPolyGT4(packet);

            primitive_code = texture->code;
            render_state->color.c.cd = primitive_code;
            render_flags = scratch->render_flags;
            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                render_state->color.c.cd = (render_flags & SPRITE_SEMI_TRANS) ? (primitive_code | GPU_CODE_SEMI_TRANS)
                                                                              : (primitive_code & ~GPU_CODE_SEMI_TRANS);
            }

            packet->color0.c.cd |= render_state->color.c.cd;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);
        }
    }

    PopMatrix();
}
