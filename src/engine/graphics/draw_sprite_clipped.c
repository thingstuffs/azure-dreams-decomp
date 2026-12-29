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


#define SET_TEXTURE_SPAN(start, extent, origin, size, angle) \
    {                                                        \
        (start) = (origin);                                  \
        (extent) = (size);                                   \
        if ((start) + (extent) >= SPRITE_UV_OVERFLOW_BIT || (angle) != 0) {   \
            (extent)--;                                      \
        }                                                    \
    }

/* Draw quads with a valid ordering depth and at least one corner near the screen. Mark the sprite offscreen if none
 * qualify. */
void draw_sprite_clipped(void *body, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    s32 translation_z;
    SpritePartCallback callback;
    SpriteQuadPacket *packet;
    s32 depth;
    SpritePartCommand *entry;
    SpriteQuadScratch *scratchpad;
    GpuContext **frame_slot;
    GpuContext *frame;

    frame_slot = &g_game_work.draw_buffer;
    frame = *frame_slot;
    scratchpad = SPRITE_SCRATCH;
    scratchpad->ordering_table = &frame->orderTag[GPU_ORDER_DEPTH_BASE];
    scratchpad->matrix_D0.t[0] = position->x.w.i;
    scratchpad->matrix_D0.t[1] = position->y.w.i;
    translation_z = position->z.w.i;
    scratchpad->vertices[0].vz = scratchpad->vertices[1].vz = scratchpad->vertices[2].vz =
        scratchpad->vertices[3].vz = 0;
    scratchpad->matrix_D0.t[2] = translation_z;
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
            SET_TEXTURE_SPAN(scratchpad->uv_u_start, scratchpad->uv_u_extent,
                             entry->data.texture.u0, entry->data.texture.width, sprite->angle_z);
            SET_TEXTURE_SPAN(scratchpad->uv_v_start, scratchpad->uv_v_extent,
                             entry->data.texture.v0, entry->data.texture.height, sprite->angle_z);

            if ((entry->flags ^ scratchpad->sprite_flags) & SPRITE_PART_FLIP_X) {
                scratchpad->vertices[0].vx = scratchpad->vertices[2].vx =
                    -entry->offset_x - scratchpad->extent_x;
                scratchpad->vertices[1].vx = scratchpad->vertices[3].vx =
                    scratchpad->vertices[0].vx - scratchpad->uv_u_extent;
            } else {
                scratchpad->vertices[0].vx = scratchpad->vertices[2].vx =
                    entry->offset_x - scratchpad->extent_x;
                scratchpad->vertices[1].vx = scratchpad->vertices[3].vx =
                    scratchpad->vertices[0].vx + scratchpad->uv_u_extent;
            }

            if ((entry->flags ^ scratchpad->sprite_flags) & SPRITE_PART_FLIP_Y) {
                scratchpad->vertices[0].vy = scratchpad->vertices[1].vy =
                    -entry->offset_y - scratchpad->extent_y;
                scratchpad->vertices[2].vy = scratchpad->vertices[3].vy =
                    scratchpad->vertices[0].vy - scratchpad->uv_v_extent;
            } else {
                scratchpad->vertices[0].vy = scratchpad->vertices[1].vy =
                    entry->offset_y - scratchpad->extent_y;
                scratchpad->vertices[2].vy = scratchpad->vertices[3].vy =
                    scratchpad->vertices[0].vy + scratchpad->uv_v_extent;
            }

            depth = RotAverage4(
                &scratchpad->vertices[0], &scratchpad->vertices[1],
                &scratchpad->vertices[2], &scratchpad->vertices[3],
                &packet->xy0.word, &packet->xy1.word, &packet->xy2.word, &packet->xy3.word,
                &scratchpad->depth_cue, &scratchpad->gte_flag);
            scratchpad->sort_depth = depth - depth_bias - 8;

            if ((u32)scratchpad->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
                if (SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y)) {
                    setlen(packet, GPU_POLY_FT4_LENGTH);
                    sprite->flags &= ~SPRITE_OFFSCREEN;

                    scratchpad->uv_u_extent += scratchpad->uv_u_start;
                    scratchpad->uv_v_extent += scratchpad->uv_v_start;
                    scratchpad->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                    scratchpad->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;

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

                    if (scratchpad->matrix_50.m[0][0] >= SPRITE_UV_TRIM_SCALE) {
                        packet->tex1.bytes.u = packet->tex3.bytes.u--;
                    }
                    if (scratchpad->matrix_50.m[1][1] >= SPRITE_UV_TRIM_SCALE) {
                        packet->tex2.bytes.v = packet->tex3.bytes.v--;
                    }
                    if (packet->xy0.parts.x > packet->xy3.parts.x) {
                        packet->tex1.bytes.u--;
                        packet->tex3.bytes.u--;
                    }
                    if (packet->xy0.parts.y > packet->xy3.parts.y) {
                        packet->tex2.bytes.v--;
                        packet->tex3.bytes.v--;
                    }

                    sprite->color.c.cd = entry->code;
                    if (scratchpad->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                        if (scratchpad->sprite_flags & SPRITE_SEMI_TRANS) {
                            sprite->color.c.cd |= GPU_CODE_SEMI_TRANS;
                        } else {
                            sprite->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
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
