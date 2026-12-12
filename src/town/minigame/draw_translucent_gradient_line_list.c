#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "town/line_packets.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "town/minigame.h"

extern void func_80065770(void *, void *, void *, void *, void *, s32);

/* Build line and draw-mode packets for each entry and link them into the ordering table. */
s32 draw_translucent_gradient_line_list(TownCollectionLine *first_entry) {
    /* GpuContext.orderTag starts at +0x70. The renderer skips the first 16 tags. */
    enum { FIRST_DEPTH_TAG = 0x70 / sizeof(GpuLinkTag) + GPU_ORDER_DEPTH_BASE };
    TownGradientLinePacket *line_packet;
    DR_MODE *mode_packet;
    ObjectNodeHeader *next;
    s32 bucket_addr;
    s32 texture_page;
    TownCollectionLine *entry;
    GameWork *arena_ptr;
    s16 *depths;
    u16 *transform_work;
    s32 *screen_xy;

    entry = first_entry;
    arena_ptr = &g_game_work;
    screen_xy = POINT_LIST_SCRATCH->screen_xy;
    depths = POINT_LIST_SCRATCH->depths;
    transform_work = POINT_LIST_SCRATCH->gte_discard;
    for (;;) {
        func_80065770(entry->points, screen_xy, depths, transform_work,
                      transform_work, 2);
        {
            GpuContext *arena;
            arena = arena_ptr->draw_buffer;
            line_packet = arena->packetCursor;
            arena->packetCursor += sizeof(*line_packet);
            arena = arena_ptr->draw_buffer;
            mode_packet = arena->packetCursor;
            arena->packetCursor = mode_packet + 1;
            texture_page = GetTPage(0, 0, 0, 0);
        }
        SetDrawMode(mode_packet, 0, 0, texture_page & 0xFFFF, 0);
        line_packet->first_color = entry->colors[0];
        line_packet->second_color = entry->colors[1];
        SetLineG2(line_packet);
        SetSemiTrans(line_packet, 1);
        line_packet->first_xy = screen_xy[0];
        line_packet->second_xy = screen_xy[1];
        {
            s32 min_depth;
            u16 first_depth;

            /* BYTES: The conversion keeps the first depth read as an unsigned halfword. */
            first_depth = depths[0];
            bucket_addr = first_depth << 0x10;
            min_depth = depths[1] << 0x10;
            if (bucket_addr < min_depth) {
                min_depth = bucket_addr >> 0x13;
            } else {
                min_depth >>= 0x13;
            }
            bucket_addr = min_depth * 4;
        }
        line_packet->tag.addr = ((GpuLinkTag *)(bucket_addr + (unsigned long)arena_ptr->draw_buffer))[FIRST_DEPTH_TAG].addr;
        ((GpuLinkTag *)(bucket_addr + (unsigned long)arena_ptr->draw_buffer))[FIRST_DEPTH_TAG].addr = (unsigned long)line_packet;
        mode_packet->tag = (mode_packet->tag & 0xFF000000) |
            ((GpuLinkTag *)(bucket_addr + (unsigned long)arena_ptr->draw_buffer))[FIRST_DEPTH_TAG].addr;
        bucket_addr += (u32)arena_ptr->draw_buffer;
        ((GpuLinkTag *)bucket_addr)[FIRST_DEPTH_TAG].addr = (u32)mode_packet;
        next = NODE_HEADER(entry)->chain_next;
        if (next == 0) {
            break;
        }
        entry = NODE_BODY(next);
    }
    return 0;
}
