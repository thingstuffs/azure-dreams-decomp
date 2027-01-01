#include "shared/gpu_packets.h"
#include "dungeon/spell/lasleep/clipped_sprite_wave_rendering.h"
#include "common.h"
#include "dungeon/menu.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"

// Append a single-dot tile at the offset map position with the given color and submit it.
void append_map_dot_tile(s32 x, s32 y, const SpriteColor *color_data, u32 *submissionTarget) {
    struct MapDotTile {
        u32 tag;
        SpriteColor color;
        s16 x, y;
    };

    u16 map_y = y;
    s32 screen_y = map_y + 192;
    GpuContext *draw_buffer = g_game_work.draw_buffer;
    struct MapDotTile *entry = draw_buffer->packetCursor;

    draw_buffer->packetCursor = entry + 1;
    setlen(entry, GPU_TILE_1_LENGTH);
    entry->x = x + 768;
    if (draw_buffer != upper_draw_context) {
        screen_y = map_y - 32;
    }
    entry->y = screen_y;
    entry->color = *color_data;
    AddPrim(submissionTarget, entry);
}
