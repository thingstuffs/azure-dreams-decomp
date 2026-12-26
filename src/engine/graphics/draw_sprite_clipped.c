#include "common.h"
#include "engine/graphics/sprite_packet.h"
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
void draw_sprite_clipped(void *body, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    s32 translation;
    SpritePartCallback callback;
    s32 x;
    s16 matrix_yy;
    s16 matrix_xx;
    SpriteQuadPacket *packet;
    s32 depth;
    s32 visible_3;
    SpritePartCommand *entry;
    SpriteQuadScratch *scratchpad;
    GpuContext **frame_slot;
    GpuContext *frame;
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
    scratchpad->vertices[0].vz = scratchpad->vertices[1].vz = scratchpad->vertices[2].vz =
        scratchpad->vertices[3].vz = 0;
    scratchpad->matrix_D0.t[2] = translation;
    packet = frame->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;
    PushMatrix();

    scratchpad->extent_x = sprite->offset_x;
    scratchpad->extent_y = sprite->offset_y;
    scratchpad->input.vx = sprite->scale_x * 2;
    scratchpad->input.vy = sprite->scale_y * 2;
    scratchpad->input.vz = 0x2000;
    scratchpad->angles.vx = sprite->angle_x;
    scratchpad->angles.vz = sprite->angle_z;
    scratchpad->angles.vy = sprite->angle_y;

    RotMatrix(&scratchpad->angles, &scratchpad->matrix_D0);
    ReadRotMatrix(&scratchpad->view_matrix);
    CompMatrix(&scratchpad->view_matrix, &scratchpad->matrix_D0, &scratchpad->matrix_50);
    ScaleMatrix(&scratchpad->matrix_50, &scratchpad->input);
    SetTransMatrix(&scratchpad->matrix_50);
    SetRotMatrix(&scratchpad->matrix_50);

    entry = sprite->source;
    scratchpad->sprite_flags = sprite->flags;

    for (;;) {
        if (!(entry->flags & SPRITE_PART_CALLBACK)) {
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

            if ((entry->flags ^ scratchpad->sprite_flags) & SPRITE_PART_FLIP_X) {
                sx = -entry->offset_x - scratchpad->extent_x;
                scratchpad->vertices[0].vx = scratchpad->vertices[2].vx = sx;
                ex = sx - scratchpad->uv_u_extent;
                scratchpad->vertices[1].vx = scratchpad->vertices[3].vx = ex;
            } else {
                sx = entry->offset_x - scratchpad->extent_x;
                scratchpad->vertices[0].vx = scratchpad->vertices[2].vx = sx;
                ex = sx + scratchpad->uv_u_extent;
                scratchpad->vertices[1].vx = scratchpad->vertices[3].vx = ex;
            }

            if ((entry->flags ^ scratchpad->sprite_flags) & SPRITE_PART_FLIP_Y) {
                sy = -entry->offset_y - scratchpad->extent_y;
                scratchpad->vertices[0].vy = scratchpad->vertices[1].vy = sy;
                ey = sy - scratchpad->uv_v_extent;
                scratchpad->vertices[2].vy = scratchpad->vertices[3].vy = ey;
            } else {
                sy = entry->offset_y - scratchpad->extent_y;
                scratchpad->vertices[0].vy = scratchpad->vertices[1].vy = sy;
                ey = sy + scratchpad->uv_v_extent;
                scratchpad->vertices[2].vy = scratchpad->vertices[3].vy = ey;
            }

            depth = RotAverage4(
                &scratchpad->vertices[0], &scratchpad->vertices[1],
                &scratchpad->vertices[2], &scratchpad->vertices[3],
                (s32 *)&packet->x0, (s32 *)&packet->x1, (s32 *)&packet->x2, (s32 *)&packet->x3,
                &scratchpad->depth_cue, &scratchpad->gte_flag);
            depth = depth - depth_bias - 8;
            scratchpad->sort_depth = depth;

            if ((u32)depth < GPU_ORDER_DEPTH_LIMIT) {
                if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
                    SPRITE_ON_SCREEN(packet->x1, packet->y1) |
                    SPRITE_ON_SCREEN(packet->x2, packet->y2) |
                    SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
                    setlen(packet, GPU_POLY_FT4_LENGTH);
                    sprite->flags &= ~SPRITE_OFFSCREEN;

                    scratchpad->uv_u_extent += scratchpad->uv_u_start;
                    scratchpad->uv_v_extent += scratchpad->uv_v_start;
                    scratchpad->uv_v_start <<= 8;
                    scratchpad->uv_v_extent <<= 8;

                    if (scratchpad->sprite_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = sprite->clut;
                    } else {
                        packet->tex0.halves.attr = sprite->clut + entry->clut;
                    }

                    packet->tex0.halves.uv = scratchpad->uv_v_start + scratchpad->uv_u_start;
                    packet->tex1.halves.uv = scratchpad->uv_v_start + scratchpad->uv_u_extent;
                    packet->tex1.halves.attr = sprite->tpage_abr ?
                        sprite->tpage_abr + (entry->tpage & ~BLEND_MASK) : entry->tpage;
                    packet->tex2.halves.uv = scratchpad->uv_v_extent + scratchpad->uv_u_start;
                    packet->tex3.halves.uv = scratchpad->uv_v_extent + scratchpad->uv_u_extent;
                    matrix_xx = scratchpad->matrix_50.m[0][0];
                    if (matrix_xx >= 0x1800) {
                        packet->tex1.bytes.u = packet->tex3.bytes.u--;
                        matrix_yy = scratchpad->matrix_50.m[1][1];
                    } else {
                        matrix_yy = scratchpad->matrix_50.m[1][1];
                    }
                    if (matrix_yy >= 0x1800) {
                        packet->tex2.bytes.v = packet->tex3.bytes.v--;
                    }
                    if (packet->x0 > packet->x3) {
                        packet->tex1.bytes.u--;
                        packet->tex3.bytes.u--;
                    }
                    if (packet->y0 > packet->y3) {
                        packet->tex2.bytes.v--;
                        packet->tex3.bytes.v--;
                    }

                    visible_2 = entry->code;
                    sprite->color.c.code = visible_2;
                    visible_3 = scratchpad->sprite_flags;
                    if (visible_3 & SPRITE_SET_SEMI_TRANS) {
                        if (visible_3 & SPRITE_SEMI_TRANS) {
                            x = visible_2 | GPU_CODE_SEMI_TRANS;
                            sprite->color.c.code = x;
                        } else {
                            x = visible_2 & ~GPU_CODE_SEMI_TRANS;
                            sprite->color.c.code = x;
                        }
                    }
                    packet->color = sprite->color;

                    addPrim(&scratchpad->ordering_table[scratchpad->sort_depth], packet);
                    packet++;
                }
            }
        } else {
            callback = entry->data.callback;
            if (callback != NULL) {
                callback(body, position, sprite, entry);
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
