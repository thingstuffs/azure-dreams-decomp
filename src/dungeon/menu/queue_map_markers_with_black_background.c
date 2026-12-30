#include "dungeon/spell/lasleep/clipped_sprite_wave_rendering.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "shared/gpu_packets.h"
#include "town/player/overlay_height_data.h"

/* Draws the nearby map markers over a black 64 by 64 square in VRAM, limited to that square, and restores the clip
 * area. */
void queue_map_markers_with_black_background(MapViewportTransition *transition) {
    GpuRectBuffer draw_rect;
    s32 rect_y;
    s32 second_buffer;
    GpuContext *draw_buffer;
    u32 *ordering_table;
    SpriteClipFillPacket *fill_packet;
    DR_AREA *area_packet;

    draw_rect.words[0] = RECT_WORD(0x300, 0xC0);
    draw_rect.words[1] = RECT_WORD(0x40, 0x40);
    draw_buffer = g_game_work.draw_buffer;
    second_buffer = draw_buffer != upper_draw_context;
    ordering_table = &draw_buffer->orderTag[GPU_ORDER_BEFORE_SCENE];
    area_packet = draw_buffer->packetCursor;
    draw_buffer->packetCursor = area_packet + 1;
    SetDrawArea(area_packet, &g_game_work.draw_buffer->draw.clip);
    AddPrim(ordering_table, area_packet);
    draw_floor_map_dots(ordering_table, transition);

    fill_packet = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = fill_packet + 1;
    fill_packet->command = GPU_COLOR_WORD(GPU_TILE, GPU_RGB_BLACK);
    fill_packet->tag.len = GPU_TILE_LENGTH;
    fill_packet->xy.word = draw_rect.words[0];
    rect_y = fill_packet->xy.parts.y;
    if (second_buffer) {
        rect_y -= OVERLAY_BUFFER_HEIGHT;
    }
    fill_packet->xy.parts.y = rect_y;
    fill_packet->size = draw_rect.words[1];
    AddPrim(ordering_table, fill_packet);

    area_packet = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = area_packet + 1;
    SetDrawArea(area_packet, &draw_rect.rect);
    AddPrim(ordering_table, area_packet);
}
