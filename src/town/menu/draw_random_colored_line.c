#include "common.h"
#include "sdk/libgte.h"
#include "shared/gpu_packets.h"
#include "town/menu/line_effects.h"
#include "shared/game_work.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "shared/entity.h"





/* Queues a randomly colored line between two projected points with draw mode commands. */
void draw_random_colored_line(Fixed1616 end_point[3], Fixed1616 start_point[3])
{
    MenuLineScratch *scratch = (MenuLineScratch *)0x1F800000;
    MenuLineG2 *line;
    DR_MODE *draw_mode;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    line = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = line + 1;
    line->vertices[0].color.word = (rand() * rand()) & 0xFFFFFF;
    line->vertices[1].color.word = (rand() * rand()) & 0xFFFFFF;
    SetLineG2(line);
    SetSemiTrans(line, GPU_SEMITRANS_ON);
    copy_position_to_vertex(&scratch->vertices[0], start_point);
    copy_position_to_vertex(&scratch->vertices[1], end_point);
    scratch->depth = RotTransPers(
        &scratch->vertices[0], &scratch->screen[0].word, &scratch->interp, &scratch->flag);
    RotTransPers(
        &scratch->vertices[1], &scratch->screen[1].word, &scratch->interp, &scratch->flag);
    scratch->depth -= 0x30;
    line->vertices[0].x = scratch->screen[0].parts.x;
    line->vertices[0].y = scratch->screen[0].parts.y;
    line->vertices[1].x = scratch->screen[1].parts.x;
    line->vertices[1].y = scratch->screen[1].parts.y;
    if (scratch->depth >= GPU_ORDER_DEPTH_COUNT) {
        scratch->depth = GPU_ORDER_LAST_DEPTH;
    }
    if (scratch->depth < 0) {
        scratch->depth = 0;
    }
    draw_mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = draw_mode + 1;
    SetDrawMode(draw_mode, 1, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0x140, 0), 0);
    addPrim(&scratch->ordering_table[scratch->depth], draw_mode);
    addPrim(&scratch->ordering_table[scratch->depth], line);
    draw_mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = draw_mode + 1;
    SetDrawMode(draw_mode, 1, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x140, 0), 0);
    addPrim(&scratch->ordering_table[scratch->depth], draw_mode);
}
