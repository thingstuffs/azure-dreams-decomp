#include "common.h"

#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "engine/effect/screen_fade.h"
#include "engine/effect.h"

#include "shared/game_work.h"
#include "town/player/overlay_height_data.h"

/* Draws a full-screen additive or subtractive fade, advances its timer, and reports completion. */
s16 draw_screen_fade_increasing_intensity(TransitionSlot *fade) {
    u32 color;
    DR_MODE *tpage;
    POLY_F4 *poly;
    GameWork *game_work;
    s32 blend_mode;
    s32 done;
    s32 elapsed;
    s16 duration;
    s32 scaled_elapsed;
    tpage = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = tpage + 1;
    done = 0;
    game_work = &g_game_work;
    poly = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = poly + 1;
    blend_mode = BLEND_RATE_ADD;
    if (fade->blend_mode == SCREEN_FADE_SUBTRACT) {
        blend_mode = BLEND_RATE_SUBTRACT;
    }
    SetDrawMode(tpage, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, blend_mode, 0, 0) & 0xFFFF, NULL);
    elapsed = fade->elapsed_frames;
    duration = fade->duration;
    if (elapsed > duration) {
        done = 1;
    }
    if (elapsed >= duration) {
        color = COLOR_WHITE;
    } else {
        scaled_elapsed = elapsed << 8;
        color = scaled_elapsed / duration;
        color += (color << 8) + (color << 16);
    }
    if (!done) {
        fade->elapsed_frames++;
    }
    *(u32 *)&poly->red = color; /* BYTES: Writing the channels separately changes the quad setup. */
    SetPolyF4(poly);
    SetSemiTrans(poly, GPU_SEMITRANS_ON);
    poly->x2 = poly->x3 = 320;
    poly->x0 = poly->x1 = 0;
    poly->y0 = poly->y2 = 0;
    poly->y1 = poly->y3 = OVERLAY_BUFFER_HEIGHT;
    addPrim(&game_work->draw_buffer->orderTag[0], poly);
    addPrim(&game_work->draw_buffer->orderTag[0], tpage);
    return done;
}
