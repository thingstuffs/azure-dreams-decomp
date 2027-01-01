#include "common.h"
#include "sdk/libgpu.h"
#include "engine/graphics/line_packet.h"
#include "town/scene/dialogue.h"
#include "town/paired_indicators.h"
#include "town/devkit/old_minigame_imports.h"

/* Builds line and draw-state packets for visible list items and links them by depth. */
s32 old_slots_draw_pay_lines(PairedIndicators *indicators, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite) {
    DevkitMinigameDrawBuffer **render_context;
    DevkitMinigameDrawBuffer *line_buffer;
    DevkitMinigameDrawBuffer *line_pool;
    DevkitMinigameDrawBuffer *mode_buffer;
    DevkitMinigameDrawBuffer *mode_pool;
    FlatLinePacket *line_packet;
    DR_MODE *draw_mode;
    void *next_packet;
    ObjectNodeHeader *next_node;
    s32 cue_and_flag[2];
    s32 *flag_out;
    s16 start_depth;
    s32 depth_index;
    u32 tpage;

    render_context = &devkit_game_work.draw_buffer;
    flag_out = &cue_and_flag[1];
    for (;;) {
        if (!(indicators->flags & INDICATORS_HIDDEN)) {
            next_packet = NULL;
            line_pool = *render_context;
            line_packet = line_pool->packet_cursor;
            line_buffer = *render_context;
            if (line_packet != NULL) {
                void *packet_end = line_packet + 1;
                void *storage_end = &line_pool->packets[sizeof(line_pool->packets)];

                if (packet_end <= storage_end) {
                    next_packet = line_packet + 1;
                }
            }
            line_buffer->packet_cursor = next_packet;
            /* BUG: An exact fit leaves the cursor one past the buffer. An overrun clears it,
             * but the write through line_packet still runs. */
            line_packet->color.word = indicators->blink_color;
            old_minigame_SetLineF2(line_packet);
            old_minigame_SetSemiTrans(line_packet, GPU_SEMITRANS_ON);
            start_depth =
                old_minigame_RotTransPers(&indicators->first.vx, &line_packet->first_xy.word,
                                          &cue_and_flag[0], flag_out);
            depth_index = (start_depth + old_minigame_RotTransPers(&indicators->second.vx, &line_packet->second_xy.word,
                                                                   &cue_and_flag[0], flag_out)) >>
                          1;
            if ((u16)depth_index < 0x200) {
                depth_index = (s16)depth_index;
                addPrim(&(*render_context)->buckets[depth_index], line_packet);

                next_packet = NULL;
                mode_pool = *render_context;
                draw_mode = mode_pool->packet_cursor;
                mode_buffer = *render_context;
                if (draw_mode != NULL) {
                    void *packet_end = draw_mode + 1;
                    void *storage_end = &mode_pool->packets[sizeof(mode_pool->packets)];

                    if (packet_end <= storage_end) {
                        next_packet = draw_mode + 1;
                    }
                }
                mode_buffer->packet_cursor = next_packet;
                /* BUG: An exact fit leaves the cursor one past the buffer. An overrun clears it,
                 * but SetDrawMode still receives the saved pointer. */
                tpage = old_minigame_GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0);
                old_minigame_SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, (u16)tpage, 0);
                addPrim(&(*render_context)->buckets[depth_index], draw_mode);
            }
        }

        next_node = NODE_HEADER(indicators)->chain_next;
        if (next_node == NULL) {
            break;
        }
        indicators = NODE_BODY(next_node);
    }
    return 0;
}
