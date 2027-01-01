#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "town/line_packets.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "town/minigame.h"

/* Build line and draw-mode packets for each entry and link them into the ordering table. */
s32 draw_translucent_gradient_line_list(TownCollectionLine *first_entry, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *unused_sprite) {
    GradientLinePacket *line_packet;
    DR_MODE *mode_packet;
    ObjectNodeHeader *next;
    s32 texture_page;
    TownCollectionLine *entry;
    GameWork *game_work;
    s16 *depths;
    u16 *transform_work;
    s32 *screen_xy;

    entry = first_entry;
    game_work = &g_game_work;
    screen_xy = POINT_LIST_SCRATCH->screen_xy;
    depths = POINT_LIST_SCRATCH->depths;
    transform_work = POINT_LIST_SCRATCH->gte_discard;
    for (;;) {
        GpuContext *arena;
        s32 min_depth;

        RotTransPersN(entry->points, (DVECTOR *)screen_xy, (u16 *)depths, transform_work,
                      transform_work, 2);
        arena = game_work->draw_buffer;
        line_packet = arena->packetCursor;
        arena->packetCursor += sizeof(*line_packet);
        arena = game_work->draw_buffer;
        mode_packet = arena->packetCursor;
        arena->packetCursor = mode_packet + 1;
        texture_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0);
        SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, texture_page & 0xFFFF, NULL);
        line_packet->vertices[0].color.word = entry->colors[0].word;
        line_packet->vertices[1].color.word = entry->colors[1].word;
        SetLineG2(line_packet);
        SetSemiTrans(line_packet, GPU_SEMITRANS_ON);
        line_packet->vertices[0].xy = screen_xy[0];
        line_packet->vertices[1].xy = screen_xy[1];

        min_depth = depths[0] < depths[1] ? depths[0] >> 3 : depths[1] >> 3;
        addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + min_depth], line_packet);
        addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + min_depth], mode_packet);
        next = NODE_HEADER(entry)->chain_next;
        if (next == NULL) {
            break;
        }
        entry = NODE_BODY(next);
    }
    return 0;
}
