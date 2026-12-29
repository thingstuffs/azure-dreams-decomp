#include "common.h"

#include "engine/window.h"
#include "sdk/libgpu.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"


/* Adds a draw-mode primitive for the texture page at (448, 256) to the ordering table. */
void queue_unwindowed_texture_draw_mode(s32 ot_index)
{
    DR_MODE *draw_mode;
    RECT texture_window;

    draw_mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = draw_mode + 1;

    texture_window.x = 0;
    texture_window.y = 0;
    texture_window.w = 0;
    texture_window.h = 0;
    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0x1C0, 0x100), &texture_window);
    AddPrim(&g_game_work.draw_buffer->orderTag[ot_index], draw_mode);
}
