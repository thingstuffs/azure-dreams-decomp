#include "common.h"

#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "engine/effect/screen_fade.h"
#include "engine/effect.h"


typedef struct {
    GpuContext *ctx;
    char pad4[0x1C0];
} D80083160_t;

extern D80083160_t g_game_work;


/* Draw a fading fullscreen overlay and advance its frame counter. */
s16 render_screen_fade_decreasing_intensity(TransitionSlot *fade)
{
    D80083160_t *render_state;
    DR_MODE *tpage_pkt;
    POLY_F4 *poly;
    s32 blend_mode;
    u16 tpage;
    s32 color;

    render_state = &g_game_work;
    if (fade->elapsed_frames >= fade->param) {
        return 1;
    }
    tpage_pkt = g_game_work.ctx->packetCursor;
    g_game_work.ctx->packetCursor = tpage_pkt + 1;
    poly = g_game_work.ctx->packetCursor;
    g_game_work.ctx->packetCursor = poly + 1;
    blend_mode = (fade->blend_mode == 0) ? 2 : 1;
    tpage = GetTPage(0, blend_mode, 0, 0);
    SetDrawMode(tpage_pkt, 0, 0, tpage, 0);
    if (fade->elapsed_frames == 0) {
        color = 0xFFFFFF;
    } else {
        color = 0x100 - ((fade->elapsed_frames << 8) / fade->param);
        color = color + ((color << 8) + (color << 16));
    }
    *(u32 *)&poly->red = color; /* BYTES: Writing the channels separately changes the quad setup. */
    SetPolyF4(poly);
    SetSemiTrans(poly, 1);
    poly->x2 = poly->x3 = 320;
    poly->x0 = poly->x1 = 0;
    poly->y0 = poly->y2 = 0;
    poly->y1 = poly->y3 = 224;
    addPrim(&render_state->ctx->orderTag[0], poly);
    addPrim(&render_state->ctx->orderTag[0], tpage_pkt);
    fade->elapsed_frames++;
    return 0;
}
