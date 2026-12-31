#include "common.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect/mesh.h"

/* Draws sprite parts as textured quads, for one node and for every node linked behind it.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Transforms and draws sprite parts as quads for every linked node using each sprite's depth offset. */
s32 draw_linked_sprite_parts_as_quads(struct CentralChildEffectState *payload, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    do {
        transform_sprite_parts_to_quads(payload, position, sprite, sprite->depth_bias);
        next = NODE_HEADER(payload)->chain_next;
        if (next == NULL) break;
        payload = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    } while (1);
    return 0;
}

#define SET_PART_COLUMNS(work, origin, width) {                             \
    s16 x = (origin) - (work)->extent_x;                                    \
    (work)->vertices[0].vx = (work)->vertices[2].vx = x;                    \
    x += (width);                                                           \
    (work)->vertices[1].vx = (work)->vertices[3].vx = x;                    \
}

#define SET_PART_ROWS(work, origin, height) {                               \
    s16 y = (origin) - (work)->extent_y;                                    \
    (work)->vertices[0].vy = (work)->vertices[1].vy = y;                    \
    y += (height);                                                          \
    (work)->vertices[2].vy = (work)->vertices[3].vy = y;                    \
}

#define SHADED_PART_ON_SCREEN(quad) (                         \
    SPRITE_ON_SCREEN((quad)->x0, (quad)->y0) |                \
    SPRITE_ON_SCREEN((quad)->x1, (quad)->y1) |                \
    SPRITE_ON_SCREEN((quad)->x2, (quad)->y2) |                \
    SPRITE_ON_SCREEN((quad)->x3, (quad)->y3))

#define SET_TEXTURE_EDGE(extent, start) { \
    (extent) += (start); \
    if ((extent) & SPRITE_UV_OVERFLOW_BIT) { \
        (extent)--; \
    } \
}

/* Transform sprite parts into textured quads, queue visible quads, and invoke part callbacks. */
void transform_sprite_parts_to_quads(struct CentralChildEffectState *callback_body, ObjectPosition *position,
                                     SpriteFrameState *sprite, s16 depth_bias) {
    enum { TILE_EFFECT_DEPTH_BIAS = 6 };
    MATRIX current_matrix;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    SpritePartCommand *part;
    ShadedSpriteQuadPacket *packet;
    s32 color;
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
    ReadRotMatrix(&current_matrix);
    CompMatrix(&current_matrix, &scratch->matrix_D0, &scratch->matrix_50);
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
                SET_PART_COLUMNS(scratch, -part->offset_x, -scratch->uv_u_extent);
            } else {
                SET_PART_COLUMNS(scratch, part->offset_x, scratch->uv_u_extent);
            }
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                SET_PART_ROWS(scratch, -part->offset_y, -scratch->uv_v_extent);
            } else {
                SET_PART_ROWS(scratch, part->offset_y, scratch->uv_v_extent);
            }

            scratch->sort_depth =
                (RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                             (s32 *)&packet->x0, (s32 *)&packet->x1, (s32 *)&packet->x2, (s32 *)&packet->x3,
                             &scratch->depth_cue, &scratch->gte_flag) -
                 depth_bias) -
                TILE_EFFECT_DEPTH_BIAS;
            if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
                if (SHADED_PART_ON_SCREEN(packet)) {
                    sprite->flags &= ~SPRITE_OFFSCREEN;
                    /* Use the full span, backing off one texel only on bit 8. */
                    SET_TEXTURE_EDGE(scratch->uv_u_extent, scratch->uv_u_start);
                    SET_TEXTURE_EDGE(scratch->uv_v_extent, scratch->uv_v_start);
                    scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                    scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
                    if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = sprite->clut;
                    } else {
                        packet->tex0.halves.attr = sprite->clut + part->clut;
                    }
                    packet->tex0.halves.uv = scratch->uv_v_start +
                                             scratch->uv_u_start;
                    packet->tex1.halves.uv = scratch->uv_v_start +
                                             scratch->uv_u_extent;
                    packet->tex1.halves.attr =
                        sprite->tpage_abr ? sprite->tpage_abr + (part->tpage & ~BLEND_MASK) : part->tpage;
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
                    /* Corners 0 and 1 carry the tint, 2 and 3 are black. */
                    color = sprite->color.word;
                    packet->color3.word = 0;
                    packet->color2.word = 0;
                    setlen(packet, GPU_POLY_GT4_LENGTH);
                    packet->color1.word = color;
                    packet->color0.word = color;
                    packet->color0.c.cd = part->code;
                    if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                        u8 draw_command;

                        if (!(scratch->sprite_flags & SPRITE_SEMI_TRANS)) {
                            draw_command = packet->color0.c.cd & ~GPU_CODE_SEMI_TRANS;
                        } else {
                            draw_command = packet->color0.c.cd | GPU_CODE_SEMI_TRANS;
                        }
                        packet->color0.c.cd = draw_command;
                    }
                    AddPrim(scratch->ordering_table + scratch->sort_depth,
                            packet);
                    packet++;
                }
            }
        } else {
            callback = part->data.callback;
            if (callback != NULL) {
                callback(callback_body, position, sprite, part);
            }
        }

        if ((s8)part->flags < 0) {
            break;
        }
    }
    PopMatrix();
    work->draw_buffer->packetCursor = packet;
}
