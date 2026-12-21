#include "common.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"


/* Transform sprite quads, clip them to the screen, and link visible packets into the ordering table. */
void draw_sprite_clipped(void *context, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    s32 translation;
    void (*callback)(void *, ObjectPosition *, SpriteFrameState *, SpritePartCommand *);
    s32 x;
    s32 packet_addr;
    s32 matrix_yy;
    s32 matrix_xx;
    POLY_FT4 *packet;
    s32 depth;
    s32 visible_0;
    s32 visible_1;
    s32 any_visible;
    u32 addr_mask;
    s32 visible_3;
    SpritePartCommand *entry;
    SpriteQuadScratch *scratchpad;
    GpuContext **frame_slot;
    GpuContext *frame;
    u8 uv_edge;
    s32 visible_2;
    s16 sx;
    s16 sy;
    s16 ex;
    s16 ey;

    frame_slot = &g_game_work.draw_buffer;
    frame = *frame_slot;
    scratchpad = SPRITE_SCRATCH;
    scratchpad->ordering_table = &frame->orderTag[GPU_ORDER_DEPTH_BASE];
    translation = position->x.w.i;
    scratchpad->matrix_D0.t[0] = translation;
    translation = position->y.w.i;
    scratchpad->matrix_D0.t[1] = translation;
    translation = position->z.w.i;
    scratchpad->vertices[3].vz = 0;
    scratchpad->vertices[2].vz = 0;
    scratchpad->vertices[1].vz = 0;
    scratchpad->vertices[0].vz = 0;
    scratchpad->matrix_D0.t[2] = translation;
    packet = frame->packetCursor;
    sprite->flags |= 0x8000;
    addr_mask = 0xFFFFFF;
    PushMatrix();

    scratchpad->extent_x = sprite->offset_x;
    scratchpad->extent_y = sprite->offset_y;
    scratchpad->input.vx = sprite->scale_x * 2;
    scratchpad->input.vy = sprite->scale_y * 2;
    scratchpad->input.vz = 0x2000;
    scratchpad->angles.vx = sprite->angle_x;
    scratchpad->angles.vz = sprite->angle_z;
    scratchpad->angles.vy = sprite->angle_y;

    RotMatrix(&SPRITE_SCRATCH->angles, &SPRITE_SCRATCH->matrix_D0);
    ReadRotMatrix(&SPRITE_SCRATCH->view_matrix);
    CompMatrix(&SPRITE_SCRATCH->view_matrix, &SPRITE_SCRATCH->matrix_D0, &SPRITE_SCRATCH->matrix_50);
    ScaleMatrix(&SPRITE_SCRATCH->matrix_50, &SPRITE_SCRATCH->input);
    SetTransMatrix(&SPRITE_SCRATCH->matrix_50);
    SetRotMatrix(&SPRITE_SCRATCH->matrix_50);

    entry = sprite->source;
    scratchpad->sprite_flags = sprite->flags;

    for (;;) {
    if (!(entry->flags & 0x20)) {
        u8 u_start;
        u8 width;
        u8 v_start;
        u8 height;

        u_start = entry->data.texture.u0;
        scratchpad->uv_u_start = u_start;
        width = entry->data.texture.width;
        scratchpad->uv_u_extent = width;
        if ((u_start + width >= 0x100) || sprite->angle_z != 0) {
            scratchpad->uv_u_extent = width - 1;
        }

        v_start = entry->data.texture.v0;
        scratchpad->uv_v_start = v_start;
        height = entry->data.texture.height;
        scratchpad->uv_v_extent = height;
        if ((v_start + height >= 0x100) || sprite->angle_z != 0) {
            scratchpad->uv_v_extent = height - 1;
        }

        if ((entry->flags ^ scratchpad->sprite_flags) & 1) {
            sx = -entry->offset_x - scratchpad->extent_x;
            scratchpad->vertices[2].vx = sx;
            scratchpad->vertices[0].vx = sx;
            ex = sx - (u16)scratchpad->uv_u_extent;
            scratchpad->vertices[3].vx = ex;
            scratchpad->vertices[1].vx = ex;
        } else {
            sx = entry->offset_x - scratchpad->extent_x;
            scratchpad->vertices[2].vx = sx;
            scratchpad->vertices[0].vx = sx;
            ex = sx + (u16)scratchpad->uv_u_extent;
            scratchpad->vertices[3].vx = ex;
            scratchpad->vertices[1].vx = ex;
        }

        if ((entry->flags ^ scratchpad->sprite_flags) & 2) {
            sy = -entry->offset_y - scratchpad->extent_y;
            scratchpad->vertices[1].vy = sy;
            scratchpad->vertices[0].vy = sy;
            ey = sy - (u16)scratchpad->uv_v_extent;
            scratchpad->vertices[3].vy = ey;
            scratchpad->vertices[2].vy = ey;
        } else {
            sy = entry->offset_y - scratchpad->extent_y;
            scratchpad->vertices[1].vy = sy;
            scratchpad->vertices[0].vy = sy;
            ey = sy + (u16)scratchpad->uv_v_extent;
            scratchpad->vertices[3].vy = ey;
            scratchpad->vertices[2].vy = ey;
        }

        depth = RotAverage4(
            &scratchpad->vertices[0], &scratchpad->vertices[1],
            &scratchpad->vertices[2], &scratchpad->vertices[3],
            (s32 *)&packet->x0, (s32 *)&packet->x1, (s32 *)&packet->x2, (s32 *)&packet->x3,
            &scratchpad->depth_cue, &scratchpad->gte_flag);
        depth = depth - depth_bias - 8;
        scratchpad->sort_depth = depth;

        if ((u32)depth < 0x1E0U) {
            visible_0 = 0;
            if ((u32)(((u16)packet->x0 + 0x20) & 0xFFFF) < 0x181U) {
                u32 clip_y = ((u16)packet->y0 + 0x20) & 0xFFFF;
                visible_0 = clip_y < 0x121U;
            }
            visible_1 = 0;
            if ((u32)(((u16)packet->x1 + 0x20) & 0xFFFF) < 0x181U) {
                u32 clip_y = ((u16)packet->y1 + 0x20) & 0xFFFF;
                visible_1 = clip_y < 0x121U;
            }
            visible_2 = 0;
            visible_0 |= visible_1;
            if ((u32)(((u16)packet->x2 + 0x20) & 0xFFFF) < 0x181U) {
                u32 clip_y = ((u16)packet->y2 + 0x20) & 0xFFFF;
                visible_2 = clip_y < 0x121U;
            }
            visible_3 = 0;
            any_visible = visible_0 | visible_2;
            if ((u32)(((u16)packet->x3 + 0x20) & 0xFFFF) < 0x181U) {
                u32 clip_y = ((u16)packet->y3 + 0x20) & 0xFFFF;
                visible_3 = clip_y < 0x121U;
            }

            if (any_visible | visible_3) {
                u16 tpage;
                s32 *ot_bucket;

                setlen(packet, 9);
                *&sprite->flags &= 0x7FFF;

                scratchpad->uv_u_extent += scratchpad->uv_u_start;
                scratchpad->uv_v_extent += scratchpad->uv_v_start;
                scratchpad->uv_v_start <<= 8;
                scratchpad->uv_v_extent <<= 8;

                if (scratchpad->sprite_flags & 0x100) {
                    packet->clut = sprite->clut;
                } else {
                    packet->clut = sprite->clut + entry->clut;
                }

                /* BYTES: Separate U and V stores change the clipped quad (P20-183b). */
                *(u16 *)&packet->u0 = (u16)scratchpad->uv_v_start + (u16)scratchpad->uv_u_start;
                /* BYTES: Separate U and V stores change the clipped quad (P20-184b). */
                *(u16 *)&packet->u1 = (u16)scratchpad->uv_v_start + (u16)scratchpad->uv_u_extent;
                visible_3 = sprite->tpage_abr;
                if (visible_3 != 0) {
                    tpage = visible_3 + (entry->tpage & 0xFF9F);
                    packet->tpage = tpage;
                    /* BYTES: Separate U and V stores change the clipped quad (P20-185b). */
                    *(u16 *)&packet->u2 = (u16)scratchpad->uv_v_extent + (u16)scratchpad->uv_u_start;
                    /* BYTES: Separate U and V stores change the clipped quad (P20-186b). */
                    *(u16 *)&packet->u3 = (u16)scratchpad->uv_v_extent + (u16)scratchpad->uv_u_extent;
                    matrix_xx = (u16)scratchpad->matrix_50.m[0][0];
                } else {
                    tpage = entry->tpage;
                    packet->tpage = tpage;
                    /* BYTES: Separate U and V stores change the clipped quad (P20-187b). */
                    *(u16 *)&packet->u2 = (u16)scratchpad->uv_v_extent + (u16)scratchpad->uv_u_start;
                    /* BYTES: Separate U and V stores change the clipped quad (P20-188b). */
                    *(u16 *)&packet->u3 = (u16)scratchpad->uv_v_extent + (u16)scratchpad->uv_u_extent;
                    matrix_xx = (u16)scratchpad->matrix_50.m[0][0];
                }
                if (((matrix_xx << 16) >> 16) >= 0x1800) {
                    uv_edge = packet->u3;
                    packet->u3 = uv_edge + 0xFF;
                    packet->u1 = uv_edge;
                    matrix_yy = (u16)scratchpad->matrix_50.m[1][1];
                } else {
                    matrix_yy = (u16)scratchpad->matrix_50.m[1][1];
                }
                if (((matrix_yy << 16) >> 16) >= 0x1800) {
                    uv_edge = packet->v3;
                    packet->v3 = uv_edge + 0xFF;
                    packet->v2 = uv_edge;
                }
                if (packet->x0 > packet->x3) {
                    packet->u1--;
                    packet->u3--;
                }
                if (packet->y0 > packet->y3) {
                    packet->v2--;
                    packet->v3--;
                }

                visible_2 = entry->code;
                sprite->color.c.code = visible_2;
                visible_3 = scratchpad->sprite_flags;
                if (visible_3 & 8) {
                    if (visible_3 & 4) {
                        x = visible_2 | 2;
                        sprite->color.c.code = x;
                    } else {
                        x = visible_2 & 0xFD;
                        sprite->color.c.code = x;
                    }
                }
                visible_0 = 0xFF000000;
                /* BYTES: Separate channel stores change the final color transfer (P20-189b). */
                *(u32 *)&packet->r0 = sprite->color.word;
                packet_addr = (u32)packet & addr_mask;

                packet->tag = (packet->tag & (u32)visible_0) |
                    (scratchpad->ordering_table[scratchpad->sort_depth] & addr_mask);
                /* the same slot as above, spelled as integer arithmetic: the pointer spelling allocates registers differently */
                ot_bucket = (s32 *)(scratchpad->sort_depth * 4 + (unsigned long)scratchpad->ordering_table);
                packet++;
                *ot_bucket = (*ot_bucket & (u32)visible_0) | packet_addr;
            }
        }
    } else {
        callback = *(void (**)(void *, ObjectPosition *, SpriteFrameState *, SpritePartCommand *))&entry->data.callback;
        if (callback != NULL) {
            callback(context, position, sprite, entry);
        }
    }

    if ((s8)entry->flags < 0) {
        break;
    }
    entry++;
    }

    PopMatrix();
    (*frame_slot)->packetCursor = packet;
}
