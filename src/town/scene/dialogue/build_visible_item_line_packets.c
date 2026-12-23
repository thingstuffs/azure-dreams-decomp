#include "common.h"
#include "engine/graphics/line_packet.h"
#include "town/scene/dialogue.h"
#include "town/paired_indicators.h"
#include "town/devkit/old_minigame_imports.h"

/* Builds line and draw-state packets for visible list items and links them by depth. */
s32 build_visible_item_line_packets(PairedIndicators *indicators)
{
    DevkitMinigameDrawBuffer **render_context;
    void *pool_or_position;
    void *pool_or_endpoint;
    DevkitMinigameDrawBuffer *buffer;
    void *work_ptr;
    void *state_work;
    u32 table_sum;
    DevkitMinigameDrawBuffer *state_pool;
    FlatLinePacket *line_packet;
    u32 *line_slot;
    u32 *state_slot;
    s32 screen_coords[2];
    s32 *screen_y;
    s16 start_depth;
    s32 depth_sum;
    s32 depth_index;
    s32 table_offset;
    u32 next;
    render_context = &devkit_game_work.draw_buffer;
    screen_y = &screen_coords[1];

    do {
        if ((indicators->flags & 1) == 0) {
            depth_index = 0;
            pool_or_position = *render_context;
            buffer = pool_or_position;
            line_packet = *(FlatLinePacket **)&buffer->packet_cursor;
            pool_or_endpoint = pool_or_position;
            if (line_packet != 0) {
                depth_index = (u32)(line_packet + 1) <= (u32)buffer + 0x108D4 ? (s32)(line_packet + 1) : 0;
            }
            buffer->packet_cursor = depth_index;

            /* BUG: The cursor is null once the packet pool is full; see GpuContext. */
            line_packet->color.word = indicators->blink_color;
            func_8006DD38(line_packet);
            func_8006DBBC(line_packet, 1);

            pool_or_position = &indicators->first_x;
            start_depth = func_8006BC50(pool_or_position, &line_packet->first_xy, &screen_coords[0], screen_y);
            pool_or_position = &indicators->second_x;
            pool_or_endpoint = &line_packet->second_xy;
            depth_index = (start_depth + func_8006BC50(pool_or_position, pool_or_endpoint, &screen_coords[0],
                screen_y)) >> 1;
            if ((u16)depth_index < 0x200) {
                depth_index = (s16)depth_index;
                table_offset = depth_index * 4;
                line_packet->tag.addr = (*render_context)->buckets[depth_index] & 0x00FFFFFF;

                table_sum = table_offset + (u32)*render_context;
                line_slot = (u32 *)(table_sum + 0xB0);
                *line_slot = (*line_slot & 0xFF000000) | ((unsigned long)line_packet & 0x00FFFFFF);

                state_pool = *render_context;
                depth_index = 0;
                depth_sum = state_pool->packet_cursor;
                state_work = state_pool;
                if (depth_sum != 0) {
                    depth_index = (u32)(depth_sum + 0xC) <= (u32)state_pool + 0x108D4 ? depth_sum + 0xC : 0;
                }

                state_pool->packet_cursor = depth_index;
                state_work = (u8 *)func_8006D9DC(0, 0, 0, 0);
                /* BUG: The cursor is null once the packet pool is full; see GpuContext. */
                func_8006F49C((u8 *)depth_sum, 0, 0, (u16)((u32)state_work), 0);

                next = (*render_context)->buckets[table_offset >> 2] & 0x00FFFFFF;
                *(u32 *)depth_sum = (*(u32 *)depth_sum & 0xFF000000) | (next & 0x00FFFFFF);

                work_ptr = *render_context;
                table_sum = table_offset + (u32)work_ptr;
                work_ptr = (u8 *)table_sum;
                state_slot = (u32 *)(work_ptr + 0xB0);
                *state_slot = (*state_slot & 0xFF000000) | (depth_sum & 0x00FFFFFF);
            }
        }

        work_ptr = NODE_HEADER(indicators)->chain_next;
        indicators = NODE_BODY(work_ptr);
    } while (work_ptr != 0);

    return 0;
}
