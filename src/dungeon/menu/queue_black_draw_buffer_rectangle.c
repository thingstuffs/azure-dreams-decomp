#include "dungeon/effect/sprite/render_rotated_effect_quads.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "shared/gpu_packets.h"

/* Queues drawing commands and a black 64-by-64 rectangle in the active draw buffer. */
void queue_black_draw_buffer_rectangle(InactiveTypeTwelveObjectBody *transition) {
    GpuRectBuffer draw_rect;
    s32 rect_y;
    s32 adjust_y;
    GpuContext *draw_buffer;
    u32 *ordering_table;
    TILE *rect_packet;
    DR_AREA *area_packet;

    draw_rect.words[0] = RECT_WORD(0x300, 0xC0);
    draw_rect.words[1] = RECT_WORD(0x40, 0x40);
    draw_buffer = g_game_work.draw_buffer;
    adjust_y = draw_buffer != upper_draw_context;
    ordering_table = &draw_buffer->orderTag[528];
    area_packet = draw_buffer->packetCursor;
    draw_buffer->packetCursor = area_packet + 1;
    SetDrawArea(area_packet, &g_game_work.draw_buffer->draw.clip);
    AddPrim(ordering_table, area_packet);
    draw_nearby_map_markers(ordering_table, transition);

    rect_packet = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = rect_packet + 1;
    /* BYTES: Separate color and command stores change the rectangle setup. */
    *(s32 *)&rect_packet->r0 = GPU_COLOR_WORD(GPU_TILE, 0);
    setlen(rect_packet, 3);
    /* BYTES: Writing the coordinates as halfwords changes the rectangle setup. */
    *(s32 *)&rect_packet->x0 = draw_rect.words[0];
    rect_y = rect_packet->y0;
    if (adjust_y) {
        rect_y -= 0xE0;
    }
    rect_packet->y0 = rect_y;
    /* BYTES: Writing the dimensions as halfwords changes the rectangle setup. */
    *(s32 *)&rect_packet->w = draw_rect.words[1];
    AddPrim(ordering_table, rect_packet);

    area_packet = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = area_packet + 1;
    SetDrawArea(area_packet, &draw_rect.rect);
    AddPrim(ordering_table, area_packet);
}
