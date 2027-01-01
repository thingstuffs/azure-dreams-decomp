/* Builds colored gradient lines from linked nodes and inserts them in depth order. */
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "town/line_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "town/map.h"

/* Writes the packed start and end colors into the line primitive. */
static __inline__ void init_line_colors(GradientLinePacket *line, u32 color0, u32 color1) {
    line->vertices[0].color.word = color0;
    line->vertices[1].color.word = color1;
}

/* Draw depth-sorted gradient lines for the linked nodes. */
s32 draw_depth_sorted_gradient_lines(TownMapFallingObject *body, struct ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite) {
    SVECTOR endpoint;
    s32 projection_param;
    s32 projection_flags;
    GameWork *game_work;
    GpuContext *render;
    GradientLinePacket *line;
    DR_MODE *draw_mode;
    ObjectNodeHeader *next_node;
    s16 start_depth;
    s16 mean_depth;
    s32 zero;

    game_work = &g_game_work;
    do {
        line = game_work->draw_buffer->packetCursor;
        game_work->draw_buffer->packetCursor = line + 1;
        init_line_colors(line, 0x202020, 0);
        SetLineG2(line);
        SetSemiTrans(line, GPU_SEMITRANS_ON);
        endpoint.vx = (u32)body->motion.x.v >> 16;
        endpoint.vy = (u32)body->motion.y.v >> 16;
        endpoint.vz = (u32)body->motion.z.v >> 16;
        start_depth = RotTransPers(&endpoint, &line->vertices[0].xy, &projection_param, &projection_flags);
        mean_depth =
            (start_depth + RotTransPers(&body->tail, &line->vertices[1].xy, &projection_param, &projection_flags)) >> 1;
        zero = 0;
        if ((u16)mean_depth < GPU_ORDER_DEPTH_LIMIT) {
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + mean_depth], line);
            render = game_work->draw_buffer;
            draw_mode = render->packetCursor;
            render->packetCursor = draw_mode + 1;
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(zero, BLEND_RATE_ADD, zero, zero) & 0xFFFF, NULL);
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + mean_depth], draw_mode);
        }
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node != NULL) {
            body = NODE_BODY(next_node);
            continue;
        }
        break;
    } while (1);
    return 0;
}
