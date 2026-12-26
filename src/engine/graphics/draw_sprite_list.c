#include "common.h"
#include "engine/graphics/sprite_packet.h"
#include "shared/game_work.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "slus/data.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"

/* Draw the sprite list as textured quads with optional horizontal and vertical flips. */
void draw_sprite_list(void)
{
    SpriteQuadScratch *scratch;
    SpriteQuadPacket *prim;
    SpritePartCommand *sprite;
    GpuContext **contexts;
    s32 tex_start;
    s32 tex_size;

    scratch = SPRITE_SCRATCH;
    prim = g_game_work.draw_buffer->packetCursor;
    contexts = &g_game_work.draw_buffer;
    scratch->translation.vz = 0;
    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz = scratch->vertices[3].vz = 0;
    PushMatrix();

    sprite = scene_sprite_draw_list;
    scratch->translation.vx = 0x100;
    scratch->translation.vy = 0xB0;
    scratch->rotation.vz = scratch->rotation.vy = scratch->rotation.vx = 0;
    TransMatrix(&scratch->matrix_50, &scratch->translation);
    RotMatrix(&scratch->rotation, &scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);

    for (;; sprite++) {
        tex_start = sprite->data.texture.u0;
        scratch->uv_u_start = tex_start;
        tex_size = sprite->data.texture.width;
        scratch->uv_u_extent = tex_size;
        if (tex_start + tex_size >= 0x100) {
            scratch->uv_u_extent = tex_size - 1;
        }

        tex_start = sprite->data.texture.v0;
        scratch->uv_v_start = tex_start;
        tex_size = sprite->data.texture.height;
        scratch->uv_v_extent = tex_size;
        if (tex_start + tex_size >= 0x100) {
            scratch->uv_v_extent = tex_size - 1;
        }

        if (sprite->flags & SPRITE_PART_FLIP_X) {
            s16 x_start;
            x_start = -sprite->offset_x;
            scratch->vertices[0].vx = scratch->vertices[2].vx = x_start;
            scratch->vertices[1].vx = scratch->vertices[3].vx = x_start - scratch->uv_u_extent;
        } else {
            s16 x_start;
            x_start = sprite->offset_x;
            scratch->vertices[0].vx = scratch->vertices[2].vx = x_start;
            scratch->vertices[1].vx = scratch->vertices[3].vx = x_start + scratch->uv_u_extent;
        }

        if (sprite->flags & SPRITE_PART_FLIP_Y) {
            s16 y_start;
            y_start = -sprite->offset_y;
            scratch->vertices[0].vy = scratch->vertices[1].vy = y_start;
            scratch->vertices[2].vy = scratch->vertices[3].vy = y_start - scratch->uv_v_extent;
        } else {
            s16 y_start;
            y_start = sprite->offset_y;
            scratch->vertices[0].vy = scratch->vertices[1].vy = y_start;
            scratch->vertices[2].vy = scratch->vertices[3].vy = y_start + scratch->uv_v_extent;
        }

        RotTransSV(&scratch->vertices[0], (SVECTOR *)&prim->x0, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[1], (SVECTOR *)&prim->x1, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[2], (SVECTOR *)&prim->x2, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[3], (SVECTOR *)&prim->x3, &scratch->gte_flag);

        scratch->uv_u_extent += scratch->uv_u_start;
        scratch->uv_v_extent =
            (scratch->uv_v_extent + scratch->uv_v_start) << 8;
        scratch->uv_v_start <<= 8;

        prim->tex0.halves.attr = sprite->clut;
        prim->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
        prim->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
        prim->tex1.halves.attr = sprite->tpage;
        prim->tex2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
        prim->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;

        if (prim->x0 > prim->x3) {
            prim->tex1.bytes.u = prim->tex3.bytes.u--;
        }
        if (prim->y0 > prim->y3) {
            prim->tex2.bytes.v = prim->tex3.bytes.v--;
        }

        setlen(prim, GPU_POLY_FT4_LENGTH);
        prim->color.c.code = GPU_POLY_FT4;
        prim->color.c.r = prim->color.c.g = prim->color.c.b = COLOR_NEUTRAL_LEVEL;
        DrawPrim(prim);
        prim++;
        if ((s8)sprite->flags < 0) {
            break;
        }
    }

    PopMatrix();
    contexts[0]->packetCursor = prim;
}
