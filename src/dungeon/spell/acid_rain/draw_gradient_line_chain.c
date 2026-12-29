/* This function also exists in the town as draw_depth_sorted_gradient_lines
 * (src/town/map/init_line_colors.c): the same source, linked into a dungeon bank. */
#include "shared/gpu_packets.h"
#include "common.h"
#include "dungeon/effect/particle/update_random_particle_field.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "town/line_packets.h"
#include "dungeon/actor.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"

/* Writes the packed start and end colors into the line primitive. */
static __inline__ void init_line_colors(GradientLinePacket *line, u32 color0, u32 color1) { line->color0.word = color0; line->color1.word = color1; }

/* Draw depth-sorted gradient lines for the linked nodes. */
s32 draw_gradient_line_chain(FallingParticleEffectBody *body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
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
        endpoint.vx = body->pos_x.w.i;
        endpoint.vy = body->pos_y.w.i;
        endpoint.vz = body->pos_z.w.i;
        start_depth = RotTransPers(&endpoint, &line->xy0, &projection_param, &projection_flags);
        mean_depth = (start_depth + RotTransPers(&body->tail, &line->xy1, &projection_param,
                                                 &projection_flags)) >> 1;
        zero = 0;
        if ((u16)mean_depth < GPU_ORDER_DEPTH_LIMIT) {
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + mean_depth], line);
            render = game_work->draw_buffer;
            draw_mode = render->packetCursor;
            render->packetCursor = draw_mode + 1;
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(zero, BLEND_RATE_ADD, zero, zero) & 0xFFFF, 0);
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + mean_depth], draw_mode);
        }
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node != 0) {
            body = NODE_BODY(next_node);
            continue;
        }
        break;
    } while (1);
    return 0;
}
