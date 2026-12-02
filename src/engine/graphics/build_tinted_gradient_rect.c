#include "common.h"
#include "engine/graphics.h"
#include "slus/data.h"
#include "slus/display_commands.h"
#include "sdk/memory.h"

/* Builds a tinted rectangle with gradient top and bottom bands (a GradientRectCommands list) and returns
 * its base. The callers hand over the list and the rectangle as bytes inside their own records. */
void *build_tinted_gradient_rect(u8 *cmd, const u8 *rect_bytes, u8 *tint)
{
    u8 edge_color[4];
    u8 center_color[4];
    u32 top_edge;
    u32 bottom_edge;
    u32 top_center;
    u32 bottom_center;
    ShadedQuadCommand *band;
    ColorCommand *middle;
    DrawModeCommand *end;
    u8 *start;
    const RECT *rect;

    memcpy(edge_color, gradient_rectangle_edge_color, 4);
    memcpy(center_color, gradient_rectangle_center_color, 4);
    bzero(cmd, 0x14);

    if ((*(s32 *)tint & 0xFFFFFF) != 0x808080) {
        edge_color[0] = (edge_color[0] * tint[0]) >> 7;
        edge_color[1] = (edge_color[1] * tint[1]) >> 7;
        edge_color[2] = (edge_color[2] * tint[2]) >> 7;
        if ((*(s32 *)tint & 0xFFFFFF) != 0x808080) {
            center_color[0] = (center_color[0] * tint[0]) >> 7;
            center_color[1] = (center_color[1] * tint[1]) >> 7;
            center_color[2] = (center_color[2] * tint[2]) >> 7;
        }
    }

    rect = (const RECT *)rect_bytes;
    band = (ShadedQuadCommand *)cmd;
    band->command.code = 0x38;
    top_edge = *(u32 *)edge_color;
    top_center = *(u32 *)center_color;
    band->command.color = top_edge;
    band->colors.vertex1_color = top_edge;
    band->colors.vertex2_color = top_center;
    band->colors.vertex3_color = top_center;
    band->command.x = rect->x;
    band->command.y = rect->y;
    band->command.width = rect->w;
    band->command.height = rect->h / 4;

    cmd += sizeof(ShadedQuadCommand);
    middle = (ColorCommand *)cmd;
    middle->code = 0x28;
    middle->color = *(u32 *)center_color;
    middle->x = rect->x;
    middle->y = rect->y + rect->h / 4;
    middle->width = rect->w;
    middle->height = rect->h / 2;

    cmd += sizeof(ColorCommand);
    band = (ShadedQuadCommand *)cmd;
    band->command.code = 0x38;
    bottom_center = *(u32 *)center_color;
    bottom_edge = *(u32 *)edge_color;
    band->command.color = bottom_center;
    band->colors.vertex1_color = bottom_center;
    band->colors.vertex2_color = bottom_edge;
    band->colors.vertex3_color = bottom_edge;
    band->command.x = rect->x;
    band->command.y = rect->y + rect->h / 4 + rect->h / 2;
    band->command.width = rect->w;
    band->command.height = rect->h - rect->h / 4 - rect->h / 2;

    cmd += sizeof(ShadedQuadCommand);
    start = cmd - 0x3C;
    end = (DrawModeCommand *)cmd;
    end->opcode = 0x81;
    end->tpage = 0x10;
    end->dither = 1;
    end->flags |= 0x80;

    return start;
}
