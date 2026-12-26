#include "common.h"
#include "shared/game_work.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_part_command.h"
#include "engine/graphics/sprite_packet.h"


extern void PushMatrix(void);
#include "sdk/libgte_matrix.h"
extern void TransMatrix(void *m, void *v, s32 z);
extern void RotMatrix(void *r, void *m);
extern struct MATRIX *ScaleMatrix(void *m, void *v);
extern void SetRotMatrix(void *m);
extern void SetTransMatrix(void *m);

/* Transform sprite parts into textured quads and add them to the ordering table. */
void draw_sprite_parts(void *unused, SpriteFrameState *sprite, s32 ot_depth)
{
    GpuContext **contexts;
    SpriteQuadScratch *scratch;
    SpriteQuadPacket *prim;
    GpuContext *context;
    SpritePartCommand *parts;
    s16 depth;
    s16 corner_x;
    s16 corner_y;
    u16 flags;
    u16 sprite_x;
    s32 origin_x;
    u8 uv_start;
    u8 uv_size;

    context = g_game_work.draw_buffer;
    scratch = SPRITE_SCRATCH;
    depth = ot_depth;
    contexts = &g_game_work.draw_buffer;
    prim = context->packetCursor;
    scratch->ordering_table = &context->orderTag[0];
    scratch->input.vz = 0x1000;
    scratch->translation.vz = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    PushMatrix();

    parts = sprite->source;
    flags = sprite->flags | SPRITE_OFFSCREEN;
    sprite->flags = flags;
    scratch->sprite_flags = flags;
    scratch->input.vx = sprite->scale_x;
    origin_x = scratch->position.vx;
    scratch->input.vy = sprite->scale_y;
    sprite_x = sprite->offset_x;
    scratch->translation.vx = origin_x + sprite_x;
    scratch->translation.vy = scratch->position.vy + sprite->offset_y;
    TransMatrix(&scratch->matrix_50, &scratch->translation, sprite_x);
    RotMatrix(&sprite->angle_x, &scratch->matrix_50);
    ScaleMatrix(&scratch->matrix_50, &scratch->input);
    SetRotMatrix(&scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);

    for (;; parts++) {
        if (!(parts->flags & SPRITE_PART_CALLBACK)) {
            u8 prim_code;
            s16 flipped_offset;
            uv_start = parts->data.texture.u0;
            scratch->uv_u_start = uv_start;
            uv_size = parts->data.texture.width;
            scratch->uv_u_extent = uv_size;
            if (uv_start + uv_size >= 0x100) {
                scratch->uv_u_extent = uv_size - 1;
            }

            uv_start = parts->data.texture.v0;
            scratch->uv_v_start = uv_start;
            uv_size = parts->data.texture.height;
            scratch->uv_v_extent = uv_size;
            if (uv_start + uv_size >= 0x100) {
                scratch->uv_v_extent = uv_size - 1;
            }

            if ((parts->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                flipped_offset = sprite->flags & SPRITE_DOUBLE_OFFSETS ? -(parts->offset_x << 1) : -parts->offset_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = flipped_offset;
                corner_x = flipped_offset - scratch->uv_u_extent;
            } else {
                s16 offset = parts->offset_x;
                if (sprite->flags & SPRITE_DOUBLE_OFFSETS) {
                    offset <<= 1;
                }
                scratch->vertices[0].vx = scratch->vertices[2].vx = offset;
                corner_x = offset + scratch->uv_u_extent;
            }
            scratch->vertices[1].vx = scratch->vertices[3].vx = corner_x;

            if ((parts->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                flipped_offset = sprite->flags & SPRITE_DOUBLE_OFFSETS ? -(parts->offset_y << 1) : -parts->offset_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = flipped_offset;
                corner_y = flipped_offset - scratch->uv_v_extent;
            } else {
                s16 offset = parts->offset_y;
                if (sprite->flags & SPRITE_DOUBLE_OFFSETS) {
                    offset <<= 1;
                }
                scratch->vertices[0].vy = scratch->vertices[1].vy = offset;
                corner_y = offset + scratch->uv_v_extent;
            }
            scratch->vertices[2].vy = scratch->vertices[3].vy = corner_y;

            gte_ldv0(&scratch->vertices[0]);
            gte_rtv0tr();
            gte_stsv(&prim->x0);

            gte_ldv0(&scratch->vertices[1]);
            gte_rtv0tr();
            gte_stsv(&prim->x1);

            gte_ldv0(&scratch->vertices[2]);
            gte_rtv0tr();
            gte_stsv(&prim->x2);

            gte_ldv0(&scratch->vertices[3]);
            gte_rtv0tr();
            gte_stsv(&prim->x3);

            prim->tag.len = GPU_POLY_FT4_LENGTH;
            sprite->flags &= ~SPRITE_OFFSCREEN;
            scratch->uv_u_extent += scratch->uv_u_start;
            scratch->uv_v_extent += scratch->uv_v_start;
            scratch->uv_v_extent <<= 8;
            scratch->uv_v_start <<= 8;

            if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                prim->tex0.halves.attr = sprite->clut;
            } else {
                prim->tex0.halves.attr = sprite->clut + parts->clut;
            }
            prim->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
            prim->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;

            if (sprite->tpage_abr != 0) {
                prim->tex1.halves.attr = sprite->tpage_abr + (parts->tpage & ~BLEND_MASK);
            } else {
                prim->tex1.halves.attr = parts->tpage;
            }
            prim->tex2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
            prim->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;

            if (scratch->matrix_50.m[0][0] >= 0x1800) {
                u8 edge_u = prim->tex3.bytes.u;
                prim->tex3.bytes.u = edge_u + 0xFF;
                prim->tex1.bytes.u = edge_u;
            }
            if (scratch->matrix_50.m[1][1] >= 0x1800) {
                u8 edge_v = prim->tex3.bytes.v;
                prim->tex3.bytes.v = edge_v + 0xFF;
                prim->tex2.bytes.v = edge_v;
            }
            if (prim->x0 > prim->x3) {
                u8 edge_u = prim->tex3.bytes.u;
                prim->tex3.bytes.u = edge_u + 0xFF;
                prim->tex1.bytes.u = edge_u;
            }
            if (prim->y0 > prim->y3) {
                u8 edge_v = prim->tex3.bytes.v;
                prim->tex3.bytes.v = edge_v + 0xFF;
                prim->tex2.bytes.v = edge_v;
            }

            prim_code = parts->code;
            sprite->color.c.code = prim_code;
            if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                u8 blend_code;
                if (scratch->sprite_flags & SPRITE_SEMI_TRANS) {
                    blend_code = prim_code | GPU_CODE_SEMI_TRANS;
                } else {
                    blend_code = prim_code & ~GPU_CODE_SEMI_TRANS;
                }
                sprite->color.c.code = blend_code;
            }

            prim->color.word = sprite->color.word;
            AddPrim(scratch->ordering_table + depth, prim);
            prim++;
        }

        if ((s8)parts->flags < 0) {
            break;
        }
    }

    PopMatrix();
    (*contexts)->packetCursor = prim;
}
