#include "shared/gpu_packets.h"
#include "dungeon/spell/lasleep/clipped_sprite_wave_rendering.h"
#include "common.h"
#include "dungeon/menu.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"


// Append a single-dot tile at the offset map position with the given color and submit it.
void append_map_dot_tile(s32 x, s32 y, const SpriteColor *color_data, u32 *submissionTarget)
{
    s32 maskedY = y & 0xFFFF;
    s32 adjustedY = maskedY + 0xC0;
    GpuContext *draw_buffer = g_game_work.draw_buffer;
    TILE_1 *entry = draw_buffer->packetCursor;
    s32 adjustedX = x + 0x300;

    draw_buffer->packetCursor = entry + 1;
    setlen(entry, GPU_TILE_1_LENGTH);
    entry->x0 = adjustedX;
    if (draw_buffer != upper_draw_context) {
        adjustedY = maskedY - 0x20;
    }
    entry->y0 = adjustedY;
    /* The color bytes and the command byte are stored as one word. */
    /* BYTES: Storing the color by member changes the compiled unit. */
    *(u32 *)&entry->r0 = color_data->word;
    AddPrim(submissionTarget, entry);
}
