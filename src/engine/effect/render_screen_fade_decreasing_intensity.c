#include "common.h"

#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "engine/effect/screen_fade.h"
#include "engine/effect.h"

#include "shared/game_work.h"
#include "town/player/overlay_height_data.h"

/* Draw a fading fullscreen overlay and advance its frame counter. */
s16 draw_screen_fade_decreasing_intensity(TransitionSlot *fade) {
    GameWork *render_state;
    DR_MODE *tpage_pkt;
    POLY_F4 *poly;
    s32 blend_mode;
    s32 color;

    render_state = &g_game_work;
    if (fade->elapsed_frames >= fade->duration) {
        return 1;
    }
    tpage_pkt = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = tpage_pkt + 1;
    poly = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = poly + 1;
    blend_mode = (fade->blend_mode == SCREEN_FADE_SUBTRACT) ? BLEND_RATE_SUBTRACT : BLEND_RATE_ADD;
    SetDrawMode(tpage_pkt, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, blend_mode, 0, 0), NULL);
    if (fade->elapsed_frames == 0) {
        color = COLOR_WHITE;
    } else {
        color = 0x100 - ((fade->elapsed_frames << 8) / fade->duration);
        color += (color << 8) + (color << 16);
    }
    *(u32 *)&poly->red = color; /* BYTES: Writing the channels separately changes the quad setup. */
    SetPolyF4(poly);
    SetSemiTrans(poly, GPU_SEMITRANS_ON);
    poly->x2 = poly->x3 = 320;
    poly->x0 = poly->x1 = 0;
    poly->y0 = poly->y2 = 0;
    poly->y1 = poly->y3 = OVERLAY_BUFFER_HEIGHT;
    addPrim(&render_state->draw_buffer->orderTag[0], poly);
    addPrim(&render_state->draw_buffer->orderTag[0], tpage_pkt);
    fade->elapsed_frames++;
    return 0;
}
