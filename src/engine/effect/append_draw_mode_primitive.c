#include "common.h"
#include "engine/effect.h"
#include "sdk/libgpu.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"

/* Adds a draw-mode primitive to the current display buffer's ordering table and advances its cursor. */
void append_draw_mode_primitive(void) {
    DR_MODE *prim = g_game_work.draw_buffer->packetCursor;

    SetDrawMode(prim, 0, GPU_DITHER_OFF, 0, NULL);

    AddPrim(&g_game_work.draw_buffer->orderTag[0x20F], prim);

    g_game_work.draw_buffer->packetCursor = prim + 1;
}
