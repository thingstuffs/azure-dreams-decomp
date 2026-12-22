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
static __inline__ void init_line_colors(TownGradientLinePacket *line, u32 color0, u32 color1) { line->first_color = color0; line->second_color = color1; }

/* Draw depth-sorted gradient lines for the linked nodes. */
s32 draw_gradient_line_chain(FallingParticleEffectBody *node)
{
    SVECTOR endpoint;
    s32 projection_param;
    s32 projection_flags;
    GameWork *town;
    GpuContext *render;
    TownGradientLinePacket *line;
    DR_MODE *draw_mode;
    ObjectNodeHeader *next_node;
    s16 start_depth;
    s32 mean_depth;
    s32 zero;

    town = &g_game_work;
    do {
        line = town->draw_buffer->packetCursor;
        town->draw_buffer->packetCursor = line + 1;
        init_line_colors(line, 0x202020, 0);
        SetLineG2(line);
        SetSemiTrans(line, 1);
        endpoint.vx = node->pos_x.w.i;
        endpoint.vy = node->pos_y.w.i;
        endpoint.vz = node->pos_z.w.i;
        start_depth = RotTransPers(&endpoint, &line->first_xy, &projection_param, &projection_flags);
        mean_depth = (start_depth + RotTransPers((u8 *)node + 0xC, &line->second_xy, &projection_param,
                                                 &projection_flags)) >> 1;
        zero = 0;
        if ((u16)mean_depth < 0x1E0U) {
            addPrim(&town->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + (s16)mean_depth], line);
            render = town->draw_buffer;
            draw_mode = render->packetCursor;
            render->packetCursor = draw_mode + 1;
            SetDrawMode(draw_mode, 0, 0, GetTPage(zero, 1, zero, zero) & 0xFFFF, 0);
            addPrim(&town->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + (s16)mean_depth], draw_mode);
        }
        next_node = NODE_HEADER(node)->chain_next;
        if (next_node != 0) {
            node = NODE_BODY(next_node);
            continue;
        }
        break;
    } while (1);
    return 0;
}
