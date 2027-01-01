#include "common.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/rotating_quad.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"

/* Build and depth-sort quad primitives from the linked entries. */
s32 build_sorted_effect_quads(RotatingFadeQuadBody *quad_entry, struct ObjectPosition *unused_position,
                              struct SpriteFrameState *unused_sprite) {
    GpuContext **draw_buffer_slot = &g_game_work.draw_buffer;
    PackedShadedQuadScratch *scratch = PACKED_SHADED_QUAD_SCRATCH;
    ProjectedShadedQuad *packet;
    DR_MODE *mode_packet;
    u32 depth_index;
    ObjectNodeHeader *next_entry;
    s32 corner3_xy;
    GpuContext *render_state;
    void *packet_start;

    render_state = *draw_buffer_slot;
    scratch->packet_cursor = render_state->packetCursor;
    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    do {
        packet_start = scratch->packet_cursor;
        packet = packet_start;
        scratch->packet_cursor = packet + 1;
        scratch->vertices[0].packed.xy = quad_entry->vertices[0].xy.word;
        scratch->vertices[1].packed.xy = quad_entry->vertices[1].xy.word;
        scratch->vertices[2].packed.xy = quad_entry->vertices[2].xy.word;
        corner3_xy = quad_entry->vertices[3].xy.word;
        scratch->vertices[0].packed.z = quad_entry->vertices[0].z;
        scratch->vertices[1].packed.z = quad_entry->vertices[1].z;
        scratch->vertices[2].packed.z = quad_entry->vertices[2].z;
        scratch->vertices[3].packed.xy = corner3_xy;
        scratch->vertices[3].packed.z = quad_entry->vertices[3].z;
        depth_index =
            RotTransPers4(&scratch->vertices[0].vector, &scratch->vertices[1].vector, &scratch->vertices[2].vector,
                          &scratch->vertices[3].vector, &packet->xy0.word, &packet->xy1.word, &packet->xy2.word,
                          &packet->xy3.word, &scratch->depth_cue, &scratch->gte_flag) -
            8;
        scratch->ot_index = depth_index;
        if (depth_index < GPU_ORDER_DEPTH_LIMIT) {
            /* Keep each colour and its fourth byte together, writing vertices 1, 0, 3, 2 in that order. */
            packet->color0.word = packet->color1.word = quad_entry->edge_01.word;
            packet->color2.word = packet->color3.word = quad_entry->edge_23.word;
            SetPolyG4(packet_start);
            packet->color0.c.cd |= GPU_CODE_SEMI_TRANS;
            AddPrim(scratch->ordering_table + scratch->ot_index, packet_start);
            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF,
                        GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);
            AddPrim(scratch->ordering_table +
                        scratch->ot_index,
                    mode_packet);
        }
        next_entry = NODE_HEADER(quad_entry)->chain_next;
        if (next_entry == NULL) {
            break;
        }
        quad_entry = NODE_BODY(next_entry);
    } while (1);
    (*draw_buffer_slot)->packetCursor = scratch->packet_cursor;
    return 0;
}
