#include "shared/vector.h"
#include "dungeon/effect/particle.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "engine/graphics/line_packet.h"
#include "dungeon/effect/shaded_quad_scratch.h"

/* Project edge midpoints and queue line and draw-mode packets in the ordering table. */
void draw_ribbon_center_lines(RibbonSegmentBody *geometry, ObjectPosition *position, SpriteFrameState *sprite,
                              s32 depth_bias) {
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GpuContext *render_state = g_game_work.draw_buffer;
    u32 sprite_code;
    GameWork *work;
    FlatLinePacket *packet;
    DR_MODE *mode;
    s8 *texture_entry;
    u32 color;
    s32 ot_index;
    u16 render_flags;
    s16 saved_depth_bias;
    MATRIX matrix;

    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    saved_depth_bias = depth_bias;
    scratch->local_matrix.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;
    work = &g_game_work;
    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture_entry = sprite->source;
    scratch->render_flags = sprite->flags;

    for (;;) {
        packet = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = packet + 1;

        scratch->vertices[0].vx = scratch->vertices[2].vx = (geometry->vertices[0][0] + geometry->vertices[1][0]) / 2;
        scratch->vertices[1].vx = scratch->vertices[3].vx = (geometry->vertices[2][0] + geometry->vertices[3][0]) / 2;
        scratch->vertices[0].vy = scratch->vertices[2].vy = (geometry->vertices[0][1] + geometry->vertices[1][1]) / 2;
        scratch->vertices[1].vy = scratch->vertices[3].vy = (geometry->vertices[2][1] + geometry->vertices[3][1]) / 2;
        scratch->vertices[0].vz = scratch->vertices[2].vz = (geometry->vertices[0][2] + geometry->vertices[1][2]) / 2;
        scratch->vertices[1].vz = scratch->vertices[3].vz = (geometry->vertices[2][2] + geometry->vertices[3][2]) / 2;

        ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
                               &scratch->vertices[3], &packet->first_xy.word, &packet->second_xy.word,
                               &packet->first_xy.word, &packet->second_xy.word,
                               &scratch->depth_cue, &scratch->gte_flag) -
                   saved_depth_bias - 6;
        scratch->ot_index = ot_index;

        render_flags = scratch->render_flags;
        if (render_flags & SPRITE_SET_SEMI_TRANS) {
            if (render_flags & SPRITE_SEMI_TRANS) {
                sprite_code = sprite->color.c.cd | GPU_CODE_SEMI_TRANS;
            } else {
                sprite_code = sprite->color.c.cd & ~GPU_CODE_SEMI_TRANS;
            }
            sprite->color.c.cd = sprite_code;
        }

        color = geometry->colors[0].word;
        setlen(packet, GPU_LINE_F2_LENGTH);
        packet->color.word = color;
        packet->color.c.cd = GPU_LINE_F2 | GPU_CODE_SEMI_TRANS;

        addPrim(&scratch->ordering_table[scratch->ot_index], packet);

        mode = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = mode + 1;
        SetDrawMode(mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);

        addPrim(&scratch->ordering_table[scratch->ot_index], mode);

        if (*texture_entry < 0) {
            break;
        }
        texture_entry += SPRITE_PART_COMMAND_BYTES;
    }

    PopMatrix();
}
