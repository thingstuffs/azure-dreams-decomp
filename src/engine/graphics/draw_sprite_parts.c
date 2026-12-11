#include "common.h"
#include "shared/game_work.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_part_command.h"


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
    POLY_FT4 *prim;
    GpuContext *context;
    SpritePartCommand *parts;
    u8 *part;
    u8 *packet;
    s32 depth;
    s16 corner_x;
    s16 corner_y;
    u16 flags;
    u16 sprite_x;
    s32 origin_x;
    u8 uv_start;
    u8 uv_size;
    s32 page_or_flags;

    (void)unused;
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
    flags = sprite->flags | 0x8000;
    sprite->flags = flags;
    scratch->sprite_flags = flags;
    part = &parts->code;
    scratch->input.vx = sprite->scale_x;
    origin_x = scratch->position.vx;
    packet = &prim->r0;
    scratch->input.vy = sprite->scale_y;
    sprite_x = sprite->offset_x;
    scratch->translation.vx = origin_x + sprite_x;
    scratch->translation.vy = scratch->position.vy + sprite->offset_y;
    TransMatrix(&scratch->matrix_50, &scratch->translation, sprite_x);
    RotMatrix(&sprite->angle_x, &scratch->matrix_50);
    ScaleMatrix(&scratch->matrix_50, &scratch->input);
    SetRotMatrix(&scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);

next_part:
    if (!(parts->flags & 0x20)) {
        s16 flipped_offset;
        uv_start = part[7];
        scratch->uv_u_start = uv_start;
        uv_size = part[9];
        scratch->uv_u_extent = uv_size;
        if (uv_start + uv_size >= 0x100) {
            scratch->uv_u_extent = uv_size - 1;
        }

        uv_start = part[8];
        scratch->uv_v_start = uv_start;
        uv_size = part[0xA];
        scratch->uv_v_extent = uv_size;
        if (uv_start + uv_size >= 0x100) {
            scratch->uv_v_extent = uv_size - 1;
        }

        if ((parts->flags ^ scratch->sprite_flags) & 1) {
            if (sprite->flags & 0x400) {
                flipped_offset = -((s8)part[1] << 1);
            } else {
                flipped_offset = -(s8)part[1];
            }
            scratch->vertices[2].vx = flipped_offset;
            scratch->vertices[0].vx = flipped_offset;
            corner_x = flipped_offset - (u16)scratch->uv_u_extent;
        } else {
            s16 offset = (s8)part[1];
            if (sprite->flags & 0x400) {
                offset <<= 1;
            }
            scratch->vertices[2].vx = offset;
            scratch->vertices[0].vx = offset;
            offset += (u16)scratch->uv_u_extent;
            corner_x = offset;
        }
        scratch->vertices[3].vx = corner_x;
        scratch->vertices[1].vx = corner_x;

        if ((parts->flags ^ scratch->sprite_flags) & 2) {
            if (sprite->flags & 0x400) {
                flipped_offset = -((s8)part[2] << 1);
            } else {
                flipped_offset = -(s8)part[2];
            }
            scratch->vertices[1].vy = flipped_offset;
            scratch->vertices[0].vy = flipped_offset;
            corner_y = flipped_offset - (u16)scratch->uv_v_extent;
        } else {
            s16 offset = (s8)part[2];
            if (sprite->flags & 0x400) {
                offset <<= 1;
            }
            scratch->vertices[1].vy = offset;
            scratch->vertices[0].vy = offset;
            offset += (u16)scratch->uv_v_extent;
            corner_y = offset;
        }
        scratch->vertices[3].vy = corner_y;
        scratch->vertices[2].vy = corner_y;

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

        packet[-1] = 9;
        sprite->flags &= 0x7FFF;
        scratch->uv_u_extent += scratch->uv_u_start;
        scratch->uv_v_extent += scratch->uv_v_start;
        scratch->uv_v_extent <<= 8;
        scratch->uv_v_start <<= 8;

        if (scratch->sprite_flags & 0x100) {
            /* BYTES: shifted +4 packet cursor required for register allocation. */
            *(u16 *)(packet + 0xA) = sprite->clut;
        } else {
            /* BYTES: shifted +4 packet and +1 part cursors required for register allocation. */
            *(u16 *)(packet + 0xA) = sprite->clut + *(u16 *)(part + 5);
        }
        /* BYTES: packed UV halfword store via shifted +4 packet cursor. */
        *(s16 *)(packet + 8) = (u16)scratch->uv_v_start + (u16)scratch->uv_u_start;
        /* BYTES: packed UV halfword store via shifted +4 packet cursor. */
        *(s16 *)(packet + 0x10) = (u16)scratch->uv_v_start + (u16)scratch->uv_u_extent;

        {
            u16 tpage;
            page_or_flags = sprite->tpage_abr;
            if (page_or_flags != 0) {
                /* BYTES: shifted +1 part cursor required for register allocation. */
                tpage = page_or_flags + (*(u16 *)(part + 3) & 0xFF9F);
            } else {
                /* BYTES: shifted +1 part cursor required for register allocation. */
                tpage = *(u16 *)(part + 3);
            }
            /* BYTES: shifted +4 packet cursor required for register allocation. */
            *(u16 *)(packet + 0x12) = tpage;
        }
        /* BYTES: packed UV halfword store via shifted +4 packet cursor. */
        *(s16 *)(packet + 0x18) = (u16)scratch->uv_v_extent + (u16)scratch->uv_u_start;
        /* BYTES: packed UV halfword store via shifted +4 packet cursor. */
        *(s16 *)(packet + 0x20) = (u16)scratch->uv_v_extent + (u16)scratch->uv_u_extent;

        if (scratch->matrix_50.m[0][0] >= 0x1800) {
            u8 edge_u = packet[0x20];
            packet[0x20] = edge_u + 0xFF;
            packet[0x10] = edge_u;
        }
        if (scratch->matrix_50.m[1][1] >= 0x1800) {
            u8 edge_v = packet[0x21];
            packet[0x21] = edge_v + 0xFF;
            packet[0x19] = edge_v;
        }
        /* BYTES: shifted +4 packet cursor required for register allocation. */
        if (*(s16 *)(packet + 4) > *(s16 *)(packet + 0x1C)) {
            u8 edge_u = packet[0x20];
            packet[0x20] = edge_u + 0xFF;
            packet[0x10] = edge_u;
        }
        /* BYTES: shifted +4 packet cursor required for register allocation. */
        if (*(s16 *)(packet + 6) > *(s16 *)(packet + 0x1E)) {
            u8 edge_v = packet[0x21];
            packet[0x21] = edge_v + 0xFF;
            packet[0x19] = edge_v;
        }

        {
            u8 prim_code;
            prim_code = part[0];
            sprite->color.c.code = prim_code;
            page_or_flags = scratch->sprite_flags;
            if (page_or_flags & 8) {
                u8 blend_code;
                if (page_or_flags & 4) {
                    blend_code = prim_code | 2;
                } else {
                    blend_code = prim_code & 0xFD;
                }
                sprite->color.c.code = blend_code;
            }
        }

        {
            POLY_FT4 *draw_prim;
            s32 ot_offset;
            draw_prim = prim;
            prim++;
            ot_offset = (s16)depth * 4;
            {
                u32 color_code;
                color_code = sprite->color.unsigned_word;
                /* BYTES: packed RGB+code word store via shifted +4 packet cursor. */
                *(u32 *)packet = color_code;
            }
            {
                u32 *ot_base;
                ot_base = scratch->ordering_table;
                packet += 0x28;
                AddPrim((u8 *)ot_base + ot_offset, draw_prim);
            }
        }
    }

    part += 0xC;
    if ((s8)parts->flags >= 0) {
        parts++;
        goto next_part;
    }

    PopMatrix();
    contexts[0]->packetCursor = prim;
}
