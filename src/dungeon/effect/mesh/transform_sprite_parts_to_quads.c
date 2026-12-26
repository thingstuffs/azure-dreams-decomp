#include "shared/gpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/effect/mesh.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"

/* This draw path supplies the body and three part arguments. */

/* Transform sprite parts into textured quads, queue visible quads, and invoke part callbacks. */
void transform_sprite_parts_to_quads(struct CentralChildEffectState *payload, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias) {
    MATRIX matrix;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    SpritePartCommand *part;
    ShadedSpriteQuadPacket *packet;
    s16 vertex_x;
    s16 vertex_y;
    s32 color;
    u32 depth;
    u16 sprite_flags;
    u8 part_command;
    u8 draw_command;
    GameWork *work = &g_game_work;
    SpritePartCallback callback;

    scratch->ordering_table = &work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->matrix_D0.t[0] = position->x.w.i;
    scratch->matrix_D0.t[1] = position->y.w.i;
    scratch->matrix_D0.t[2] = position->z.w.i;
    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz =
        scratch->vertices[3].vz = 0;
    packet = work->draw_buffer->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;
    PushMatrix();
    scratch->extent_x = sprite->offset_x;
    scratch->extent_y = sprite->offset_y;
    scratch->input.vx = sprite->scale_x * 2;
    scratch->input.vy = sprite->scale_y * 2;
    scratch->input.vz = 0;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->matrix_D0, &scratch->matrix_50);
    ScaleMatrix(&scratch->matrix_50, &scratch->input);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);

    part = sprite->source;
    scratch->sprite_flags = sprite->flags;
    for (;; part++) {
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                vertex_x = -part->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = vertex_x;
                vertex_x -= scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = vertex_x;
            } else {
                vertex_x = part->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = vertex_x;
                vertex_x = vertex_x + scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = vertex_x;
            }
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                vertex_y = -part->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = vertex_y;
                vertex_y -= scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = vertex_y;
            } else {
                vertex_y = part->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = vertex_y;
                vertex_y = vertex_y + scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = vertex_y;
            }

            depth = (RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                                   &scratch->vertices[2], &scratch->vertices[3],
                                   (s32 *)&packet->x0, (s32 *)&packet->x1,
                                   (s32 *)&packet->x2, (s32 *)&packet->x3,
                                   &scratch->depth_cue, &scratch->gte_flag) - depth_bias) - 6;
            scratch->sort_depth = depth;
            if (depth < GPU_ORDER_DEPTH_LIMIT) {
                if (SPRITE_ON_SCREEN(packet->x0, packet->y0)
                    | SPRITE_ON_SCREEN(packet->x1, packet->y1)
                    | SPRITE_ON_SCREEN(packet->x2, packet->y2)
                    | SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
                    sprite->flags &= ~SPRITE_OFFSCREEN;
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
                    if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = sprite->clut;
                    } else {
                        packet->tex0.halves.attr = sprite->clut + part->clut;
                    }
                    packet->tex0.halves.uv = scratch->uv_v_start
                        + scratch->uv_u_start;
                    packet->tex1.halves.uv = scratch->uv_v_start
                        + scratch->uv_u_extent;
                    packet->tex1.halves.attr = sprite->tpage_abr ?
                        sprite->tpage_abr + (part->tpage & ~BLEND_MASK) : part->tpage;
                    packet->tex2.halves.uv = scratch->uv_v_extent
                        + scratch->uv_u_start;
                    packet->tex3.halves.uv = scratch->uv_v_extent
                        + scratch->uv_u_extent;
                    if (packet->x0 > packet->x3) {
                        packet->tex1.bytes.u--;
                        packet->tex3.bytes.u--;
                    }
                    if (packet->y0 > packet->y3) {
                        packet->tex2.bytes.v--;
                        packet->tex3.bytes.v--;
                    }
                    color = sprite->color.word;
                    packet->color3.word = 0;
                    packet->color2.word = 0;
                    setlen(packet, GPU_POLY_GT4_LENGTH);
                    packet->color1.word = color;
                    packet->color0.word = color;
                    part_command = part->code;
                    packet->color0.c.code = part_command;
                    sprite_flags = scratch->sprite_flags;
                    if (sprite_flags & SPRITE_SET_SEMI_TRANS) {
                        draw_command = sprite_flags & SPRITE_SEMI_TRANS;
                        if (draw_command == 0) {
                            draw_command = part_command & ~GPU_CODE_SEMI_TRANS;
                        } else {
                            draw_command = part_command | GPU_CODE_SEMI_TRANS;
                        }
                        packet->color0.c.code = draw_command;
                    }
                    AddPrim(scratch->ordering_table + scratch->sort_depth,
                        packet);
                    packet++;
                }
            }
        } else {
            callback = part->data.callback;
            if (callback != 0) {
                callback(payload, position, sprite, part);
            }
        }

        if ((s8)part->flags < 0) {
            break;
        }
    }
    PopMatrix();
    work->draw_buffer->packetCursor = packet;
}
