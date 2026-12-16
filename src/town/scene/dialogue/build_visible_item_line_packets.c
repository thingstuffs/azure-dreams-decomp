#include "common.h"
#include "engine/graphics/line_packet.h"
#include "town/scene/dialogue.h"
#include "town/paired_indicators.h"
#include "town/devkit/old_minigame_imports.h"

/* Builds line and draw-state packets for visible list items and links them by depth. */
s32 build_visible_item_line_packets(PairedIndicators *item)
{
    DevkitMinigameDrawBuffer **render_context;
    void *pool_or_position;
    void *pool_or_endpoint;
    DevkitMinigameDrawBuffer *buffer;
    DevkitMinigameDrawBuffer *line_table;
    void *work_ptr;
    void *state_work;
    u32 table_sum;
    DevkitMinigameDrawBuffer *state_pool;
    DevkitMinigameDrawBuffer *state_table;
    FlatLinePacket *line_packet;
    u32 *line_slot;
    u32 *state_head;
    u32 *state_slot;
    s32 screen_coords[2];
    s32 *screen_y;
    s32 *out_x;
    s32 *out_y;
    s32 start_depth;
    s32 depth_sum;
    s32 first_depth;
    s32 end_depth;
    s32 depth_index;
    s32 table_offset;
    u32 next;
    u32 pool_limit;

    render_context = &D_8012F130.draw_buffer;
    screen_y = &screen_coords[1];

    do {
        if ((item->flags & 1) == 0) {
            depth_index = 0;
            pool_or_position = *render_context;
            buffer = pool_or_position;
            line_packet = *(FlatLinePacket **)&buffer->packet_cursor;
            pool_or_endpoint = pool_or_position;
            if (line_packet != 0) {
                pool_limit = 0x108D4;
                depth_index = (s32)(unsigned long)(line_packet + 1);
                pool_limit += (u32)pool_or_endpoint;
                pool_limit = (u32)depth_index <= pool_limit;
                pool_limit = -pool_limit;
                depth_index = (s32)((u32)depth_index & pool_limit);
            }
            buffer->packet_cursor = depth_index;

            /* BUG: The cursor is null once the packet pool is full; see GpuContext. */
            line_packet->color.word = item->blink_color;
            func_8006DD38(line_packet);
            func_8006DBBC(line_packet, 1);

            pool_or_position = &item->first_x;
            start_depth = func_8006BC50(pool_or_position, &line_packet->first_xy, &screen_coords[0], screen_y);
            pool_or_position = &item->second_x;
            pool_or_endpoint = &line_packet->second_xy;
            out_x = &screen_coords[0];
            out_y = screen_y;
            first_depth = start_depth;
            end_depth = func_8006BC50(pool_or_position, pool_or_endpoint, out_x, out_y);
            depth_sum = (s16)first_depth + end_depth;
            depth_index = depth_sum >> 1;
            if ((u16)depth_index < 0x200) {
                depth_index = (s16)depth_index;
                table_offset = depth_index * 4;
                line_table = *render_context;
                next = line_table->buckets[depth_index] & 0x00FFFFFF;
                line_packet->tag.addr = next;

                work_ptr = *render_context;
                table_sum = table_offset + (u32)work_ptr;
                work_ptr = (u8 *)table_sum;
                line_slot = (u32 *)(work_ptr + 0xB0);
                *line_slot = (*line_slot & 0xFF000000) | ((unsigned long)line_packet & 0x00FFFFFF);

                state_pool = *render_context;
                depth_index = 0;
                depth_sum = state_pool->packet_cursor;
                state_work = state_pool;
                if (depth_sum != 0) {
                    pool_limit = 0x108D4;
                    depth_index = depth_sum + 0xC;
                    pool_limit += (u32)state_work;
                    pool_limit = (u32)depth_index <= pool_limit;
                    pool_limit = -pool_limit;
                    depth_index = (s32)((u32)depth_index & pool_limit);
                }

                state_pool->packet_cursor = depth_index;
                state_work = (u8 *)func_8006D9DC(0, 0, 0, 0);
                /* BUG: The cursor is null once the packet pool is full; see GpuContext. */
                func_8006F49C((u8 *)depth_sum, 0, 0, (u16)((u32)state_work), 0);

                state_table = *render_context;
                state_head = &state_table->buckets[table_offset >> 2];
                next = *state_head & 0x00FFFFFF;
                *(u32 *)depth_sum = (*(u32 *)depth_sum & 0xFF000000) | (next & 0x00FFFFFF);

                work_ptr = *render_context;
                table_sum = table_offset + (u32)work_ptr;
                work_ptr = (u8 *)table_sum;
                state_slot = (u32 *)(work_ptr + 0xB0);
                *state_slot = (*state_slot & 0xFF000000) | ((u32)depth_sum & 0x00FFFFFF);
            }
        }

        work_ptr = NODE_HEADER(item)->chain_next;
        item = NODE_BODY(work_ptr);
    } while (work_ptr != 0);

    return 0;
}
