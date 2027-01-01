/* Troll-family effect renderer: draws an effect's motion vector as a chain of short flat lines. */
#include "common.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "sdk/libgpu.h"
#include "engine/graphics/line_packet.h"
#include "dungeon/monster/troll.h"
#include "dungeon/monster/troll/draw_segmented_motion_lines.h"

/* Divide the vector into at least one flat line, one per full 16 units on the longer horizontal axis. Both
 * transparency flags must be set for blending. Insert the draw mode ahead of the last segment. */
void draw_segmented_motion_lines(FlashLineBody *body,
                                 ObjectPosition *position, SpriteFrameState *sprite, s32 depth_bias) {
    GpuContext **context_ref = &g_game_work.draw_buffer;
    GpuContext *initial_context = *context_ref;
    SegmentedLineScratch *scratch = SEGMENTED_LINE_SCRATCH;
    FlatLinePacket *line;
    DR_MODE *draw_mode;
    MATRIX matrix;
    s32 length, segments, index;
    s32 color;
    u16 draw_page;
    s16 saved_depth_bias = depth_bias;

    scratch->ordering_table = &initial_context->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->rotation.t[0] = position->x.w.i;
    scratch->rotation.t[1] = position->y.w.i;
    scratch->rotation.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;
    PushMatrix();
    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->rotation);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->rotation, &scratch->transform);
    ScaleMatrix(&scratch->transform, &scratch->scale);
    SetTransMatrix(&scratch->transform);
    SetRotMatrix(&scratch->transform);
    scratch->flags = sprite->flags;
    length = abs(body->vector_x.w.i) <= abs(body->vector_y.w.i) ? abs(body->vector_y.w.i) : abs(body->vector_x.w.i);
    segments = length / 16;
    if (segments == 0) segments = 1;
    for (index = 0; index < segments; index++) {
        line = (*context_ref)->packetCursor;
        (*context_ref)->packetCursor = line + 1;
        scratch->point[0].vx = scratch->point[2].vx = body->vector_x.w.i * index / segments;
        scratch->point[1].vx = scratch->point[3].vx = body->vector_x.w.i * (index + 1) / segments;
        scratch->point[0].vy = scratch->point[2].vy = body->vector_y.w.i * index / segments;
        scratch->point[1].vy = scratch->point[3].vy = body->vector_y.w.i * (index + 1) / segments;
        scratch->point[0].vz = scratch->point[2].vz = body->vector_z.w.i * index / segments;
        scratch->point[1].vz = scratch->point[3].vz = body->vector_z.w.i * (index + 1) / segments;
        scratch->depth = RotAverage4(&scratch->point[0], &scratch->point[1], &scratch->point[2], &scratch->point[3],
                                     &line->first_xy.word, &line->second_xy.word,
                                     &line->first_xy.word, &line->second_xy.word,
                                     &scratch->projection, &scratch->projection_flags) -
                         saved_depth_bias - 6;
        if (scratch->flags & SPRITE_SET_SEMI_TRANS) {
            if (scratch->flags & SPRITE_SEMI_TRANS) sprite->color.c.cd |= GPU_CODE_SEMI_TRANS;
            else sprite->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
        }
        color = sprite->color.word;
        setlen(line, GPU_LINE_F2_LENGTH);
        line->color.word = color;
        line->color.c.cd = GPU_LINE_F2;
        if (scratch->flags & SPRITE_SET_SEMI_TRANS) {
            if (scratch->flags & SPRITE_SEMI_TRANS) line->color.c.cd |= GPU_CODE_SEMI_TRANS;
            else line->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
        }
        addPrim(&scratch->ordering_table[scratch->depth], line);
    }
    draw_mode = (*context_ref)->packetCursor;
    (*context_ref)->packetCursor = draw_mode + 1;
    draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, draw_page, NULL);
    addPrim(&scratch->ordering_table[scratch->depth], draw_mode);
    PopMatrix();
}
