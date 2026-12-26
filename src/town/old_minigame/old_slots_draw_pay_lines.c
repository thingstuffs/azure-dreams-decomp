#include "common.h"
#include "sdk/libgpu.h"
#include "engine/graphics/line_packet.h"
#include "town/scene/dialogue.h"
#include "town/paired_indicators.h"
#include "town/devkit/old_minigame_imports.h"

/* Builds line and draw-state packets for visible list items and links them by depth. */
s32 old_slots_draw_pay_lines(PairedIndicators *indicators)
{
    DevkitMinigameDrawBuffer **render_context;
    DevkitMinigameDrawBuffer *line_buffer;
    DevkitMinigameDrawBuffer *line_pool;
    DevkitMinigameDrawBuffer *mode_buffer;
    DevkitMinigameDrawBuffer *mode_pool;
    FlatLinePacket *line_packet;
    DR_MODE *draw_mode;
    void *next_packet;
    ObjectNodeHeader *next_node;
    s32 screen_coords[2];
    s32 *screen_y;
    s16 start_depth;
    s32 depth_index;
    u32 tpage;

    render_context = &devkit_game_work.draw_buffer;
    screen_y = &screen_coords[1];
    for (;;) {
        if (!(indicators->flags & 1)) {
            next_packet = 0;
            line_pool = *render_context;
            line_packet = line_pool->packet_cursor;
            line_buffer = *render_context;
            if (line_packet != 0) {
                next_packet = line_packet + 1 <= (FlatLinePacket *)(line_pool + 1) ? line_packet + 1 : 0;
            }
            line_buffer->packet_cursor = next_packet;
            /* BUG: The cursor is null once the packet pool is full; see GpuContext. */
            line_packet->color.word = indicators->blink_color;
            func_8006DD38(line_packet);
            func_8006DBBC(line_packet, 1);
            start_depth = func_8006BC50(&indicators->first_x, &line_packet->first_xy, &screen_coords[0], screen_y);
            depth_index = (start_depth + func_8006BC50(&indicators->second_x, &line_packet->second_xy,
                &screen_coords[0], screen_y)) >> 1;
            if ((u16)depth_index < 0x200) {
                depth_index = (s16)depth_index;
                addPrim(&(*render_context)->buckets[depth_index], line_packet);

                next_packet = 0;
                mode_pool = *render_context;
                draw_mode = mode_pool->packet_cursor;
                mode_buffer = *render_context;
                if (draw_mode != 0) {
                    next_packet = draw_mode + 1 <= (DR_MODE *)(mode_buffer + 1) ? draw_mode + 1 : 0;
                }
                mode_pool->packet_cursor = next_packet;
                /* BUG: The cursor is null once the packet pool is full; see GpuContext. */
                tpage = func_8006D9DC(0, 0, 0, 0);
                func_8006F49C(draw_mode, 0, 0, (u16)tpage, 0);
                /* BYTES: The link is written in two steps with a new read of the buffer; addPrim orders the null of the cursor differently. */
                setaddr(draw_mode, getaddr(&(*render_context)->buckets[depth_index]));
                mode_buffer = *render_context;
                setaddr(&mode_buffer->buckets[depth_index], draw_mode);
            }
        }

        next_node = NODE_HEADER(indicators)->chain_next;
        if (next_node == 0) {
            break;
        }
        indicators = NODE_BODY(next_node);
    }
    return 0;
}
