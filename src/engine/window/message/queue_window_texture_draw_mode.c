#include "common.h"

#include "engine/window/message.h"
#include "sdk/libgpu.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"


/* Queue a draw mode primitive with a 64-by-32 texture window at the given ordering table index. */
void queue_window_texture_draw_mode(s32 ot_index)
{
    DR_MODE *draw_mode;
    RECT texture_window;

    draw_mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = draw_mode + 1;

    texture_window.x = 0;
    texture_window.y = 0;
    texture_window.w = 0x40;
    texture_window.h = 0x20;
    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0x1C0, 0x100), &texture_window);
    AddPrim(&g_game_work.draw_buffer->orderTag[ot_index], draw_mode);
}
