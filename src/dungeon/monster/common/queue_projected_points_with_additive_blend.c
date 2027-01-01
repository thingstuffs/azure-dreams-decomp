#include "shared/gpu_packets.h"
#include "shared/dungeon_effect_views.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/effect/mesh.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/shaded_quad_scratch.h"

/* Project the chain and queue one additive pixel for each point within the ordering table's depth range. */
s32 queue_projected_points_with_additive_blend(PointRecord *point, ObjectPosition *position,
                                               struct SpriteFrameState *unused_sprite) {
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GameWork *globals = &g_game_work;
    GpuContext *render_state = globals->draw_buffer;
    PointPacket *first_packet = render_state->packetCursor;
    PointPacket *packet;
    s32 ot_index;

    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = first_packet;
    for (;;) {
        ObjectNodeHeader *next_node;

        scratch->position.vx = position->x.w.i;
        packet = scratch->packet_cursor;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;

        scratch->packet_cursor = packet + 1;
        ot_index = RotTransPers(&scratch->position, &packet->xy,
                                &scratch->depth_cue, &scratch->gte_flag);
        scratch->ot_index = ot_index;

        if ((u32)ot_index < GPU_ORDER_DEPTH_LIMIT) {
            DR_MODE *mode_packet;
            u8 r;
            u8 g;
            u8 b;

            packet->color.word = point->color;
            setlen(packet, GPU_TILE_1_LENGTH);
            r = packet->color.c.r;
            g = packet->color.c.g;
            b = packet->color.c.b;
            packet->color.c.r = r;
            packet->color.c.g = g;
            packet->color.c.b = b;
            packet->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);

            addPrim(&scratch->ordering_table[scratch->ot_index], mode_packet);
        }

        next_node = NODE_HEADER(point)->chain_next;

        if (next_node == NULL)
            break;
        point = NODE_BODY(next_node);
        position = next_node->position;
    }

    globals->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}
