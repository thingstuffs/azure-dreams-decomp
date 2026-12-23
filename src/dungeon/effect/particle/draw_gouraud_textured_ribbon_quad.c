#include "shared/gpu_packets.h"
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
void draw_gouraud_textured_ribbon_quad(RibbonSegmentBody *quad, ObjectPosition *position, SpriteFrameState *render_state, s16 depth_bias)
{
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GpuContext *draw_context;
    POLY_GT4 *packet;
    SpritePartTexture *texture;
    s32 ot_index;
    u16 render_flags;
    u8 tex_flags;
    MATRIX view_matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_state->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = 0x2000;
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
    scratch->uv_u_start = texture->u0;
    scratch->uv_v_start = texture->v0;
    scratch->uv_u_extent = texture->width;
    scratch->uv_v_extent = texture->height;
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

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                             &scratch->vertices[2], &scratch->vertices[3],
                             (s32 *)&packet->x0, (s32 *)&packet->x1,
                             (s32 *)&packet->x2, (s32 *)&packet->x3,
                             &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < 0x1E0) {
        if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
            SPRITE_ON_SCREEN(packet->x1, packet->y1) |
            SPRITE_ON_SCREEN(packet->x2, packet->y2) |
            SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
            render_state->flags &= ~SPRITE_OFFSCREEN;

            scratch->uv_u_extent += scratch->uv_u_start;
            if (scratch->uv_u_extent & 0x100) {
                scratch->uv_u_extent--;
            }
            scratch->uv_v_extent += scratch->uv_v_start;
            if (scratch->uv_v_extent & 0x100) {
                scratch->uv_v_extent--;
            }
            scratch->uv_v_start <<= 8;
            scratch->uv_v_extent <<= 8;

            if (render_state->clut) {
                if (scratch->render_flags & 0x100) {
                    packet->clut = render_state->clut;
                } else {
                    packet->clut = render_state->clut + texture->clut;
                }
            } else {
                packet->clut = texture->clut;
            }

            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
            *(u16 *)&packet->u0 = scratch->uv_v_start +
                                      scratch->uv_u_start;
            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
            *(u16 *)&packet->u1 = scratch->uv_v_start +
                                       scratch->uv_u_extent;

            if (render_state->tpage_abr) {
                packet->tpage = render_state->tpage_abr + (texture->tpage & 0xFF9F);
            } else {
                packet->tpage = texture->tpage;
            }

            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
            *(u16 *)&packet->u2 = scratch->uv_v_extent +
                                       scratch->uv_u_start;
            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
            *(u16 *)&packet->u3 = scratch->uv_v_extent +
                                       scratch->uv_u_extent;

            if (packet->x0 > packet->x3) {
                packet->u1--;
                packet->u3--;
            }
            if (packet->y0 > packet->y3) {
                packet->v2--;
                packet->v3--;
            }

            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->r0 = quad->colors[0].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->r1 = quad->colors[1].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->r2 = quad->colors[2].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->r3 = quad->colors[3].word;

            SetPolyGT4(packet);

            tex_flags = texture->code;
            render_state->color.c.code = tex_flags;
            render_flags = scratch->render_flags;
            if (render_flags & 8) {
                render_state->color.c.code = (render_flags & 4) ?
                    (tex_flags | 2) : (tex_flags & 0xFD);
            }

            packet->code |= render_state->color.c.code;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);
        }
    }

    PopMatrix();
}

