#include "engine/graphics/line_packet.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"

/* The centre and both edges of a shaded horizontal line share an ordering table entry. */
enum ShadedLineOrder {
    SHADED_LINE_ORDER = 112, /* Queue the centre line and its two dim edges at the same depth */
};

/* Draw a shaded horizontal line with dimmer translucent lines above and below. */
void draw_shaded_horizontal_line(s16 x, s16 y, s16 width, s16 shade_step)
{
    FlatLineXYPacket *center_line;
    FlatLineXYPacket *upper_line;
    FlatLineXYPacket *lower_line;
    s16 red_green;
    s16 blue;

    GameWork *draw_work = &g_game_work;
    if (shade_step < 0x11) {
        blue = shade_step * 8 + 0x80;
        if (blue == 0x100) {
            blue = COLOR_CHANNEL_MAX;
        }
        red_green = shade_step * 8 + 0x40;
    } else {
        blue = 0x200 - shade_step * 16;
        red_green = 0x100 - shade_step * 8;
    }

    center_line = draw_work->draw_buffer->packetCursor;
    draw_work->draw_buffer->packetCursor = center_line + 1;
    center_line->tag.len = GPU_LINE_F2_LENGTH;
    center_line->code = GPU_LINE_F2;
    center_line->r0 = red_green;
    center_line->g0 = red_green;
    center_line->b0 = blue;
    if (x > 0) {
        center_line->x0 = 0;
        center_line->y0 = y;
        center_line->x1 = x + width - 1;
        center_line->y1 = y;
    } else {
        center_line->x0 = x;
        center_line->y0 = y;
        center_line->x1 = x + width - 1;
        center_line->y1 = y;
    }
    addPrim(&draw_work->draw_buffer->orderTag[SHADED_LINE_ORDER], center_line);

    blue = blue / 3;
    blue = blue * 2;
    red_green = red_green / 3;
    red_green = red_green * 2;

    upper_line = draw_work->draw_buffer->packetCursor;
    draw_work->draw_buffer->packetCursor = upper_line + 1;
    upper_line->tag.len = GPU_LINE_F2_LENGTH;
    upper_line->code = GPU_LINE_F2 | GPU_CODE_SEMI_TRANS;
    upper_line->r0 = red_green;
    upper_line->g0 = red_green;
    upper_line->b0 = blue;
    if (x > 0) {
        upper_line->x0 = 0;
        upper_line->y0 = y - 1;
        upper_line->x1 = x + width - 1;
        upper_line->y1 = y - 1;
    } else {
        upper_line->x0 = x;
        upper_line->y0 = y - 1;
        upper_line->x1 = x + width - 1;
        upper_line->y1 = y - 1;
    }
    addPrim(&draw_work->draw_buffer->orderTag[SHADED_LINE_ORDER], upper_line);

    lower_line = draw_work->draw_buffer->packetCursor;
    draw_work->draw_buffer->packetCursor = lower_line + 1;
    lower_line->tag.len = GPU_LINE_F2_LENGTH;
    lower_line->code = GPU_LINE_F2 | GPU_CODE_SEMI_TRANS;
    lower_line->r0 = red_green;
    lower_line->g0 = red_green;
    lower_line->b0 = blue;
    if (x > 0) {
        lower_line->x0 = 0;
        lower_line->y0 = y + 1;
        lower_line->x1 = x + width - 1;
        lower_line->y1 = y + 1;
    } else {
        lower_line->x0 = x;
        lower_line->y0 = y + 1;
        lower_line->x1 = x + width - 1;
        lower_line->y1 = y + 1;
    }
    addPrim(&draw_work->draw_buffer->orderTag[SHADED_LINE_ORDER], lower_line);
}
