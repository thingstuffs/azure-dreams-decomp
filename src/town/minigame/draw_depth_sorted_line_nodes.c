#include "engine/graphics/line_packet.h"
#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "town/minigame.h"
#include "town/paired_indicators.h"

/* Queue enabled nodes as line primitives with draw modes, sorted by average depth. */
s32 draw_depth_sorted_line_nodes(PairedIndicators *indicators, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite) {
    s32 cue_and_flags[2];
    s32 *gte_flags;
    GameWork *town_state;
    GpuContext *render_state;
    FlatLinePacket *line_prim;
    DR_MODE *draw_mode_prim;
    ObjectNodeHeader *next_link;
    s16 first_depth;
    s16 avg_depth;

    town_state = &g_game_work;
    gte_flags = &cue_and_flags[1];
    for (;;) {
        if (!(indicators->flags & INDICATORS_HIDDEN)) {
            render_state = town_state->draw_buffer;
            line_prim = render_state->packetCursor;
            render_state->packetCursor = line_prim + 1;
            line_prim->color.word = indicators->blink_color;
            SetLineF2(line_prim);
            SetSemiTrans(line_prim, GPU_SEMITRANS_ON);
            first_depth = RotTransPers(&indicators->first, &line_prim->first_xy.word,
                                       &cue_and_flags[0], gte_flags);
            avg_depth = (first_depth +
                         RotTransPers(&indicators->second, &line_prim->second_xy.word, &cue_and_flags[0], gte_flags)) >>
                        1;
            if ((u16)avg_depth < GPU_ORDER_DEPTH_LIMIT) {
                addPrim(&town_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + avg_depth], line_prim);

                render_state = town_state->draw_buffer;
                draw_mode_prim = render_state->packetCursor;
                render_state->packetCursor = draw_mode_prim + 1;
                SetDrawMode(draw_mode_prim, 0, GPU_DITHER_OFF,
                            GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0) & 0xFFFF, NULL);
                addPrim(&town_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + avg_depth], draw_mode_prim);
            }
        }

        next_link = NODE_HEADER(indicators)->chain_next;
        if (next_link != NULL) {
            indicators = NODE_BODY(next_link);
            continue;
        }
        break;
    }
    return 0;
}
