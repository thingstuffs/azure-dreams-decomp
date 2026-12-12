#include "common.h"
#include "engine/graphics.h"
#include "slus/data.h"
#include "slus/display_commands.h"
#include "sdk/memory.h"

/* Builds a tinted rectangle with gradient top and bottom bands (a GradientRectCommands list) and returns
 * its base. The callers supply the destination inside their own records. */
void *build_tinted_gradient_rect(u8 *cmd, const RECT *rect_bytes, const SpriteColor *tint)
{
    u8 edge_color[4];
    SpriteColor center_color;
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
    memcpy(&center_color, gradient_rectangle_center_color, 4);
    bzero(cmd, 0x14);

    if ((tint->word & 0xFFFFFF) != 0x808080) {
        edge_color[0] = (edge_color[0] * tint->c.r) >> 7;
        edge_color[1] = (edge_color[1] * tint->c.g) >> 7;
        edge_color[2] = (edge_color[2] * tint->c.b) >> 7;
        if ((tint->word & 0xFFFFFF) != 0x808080) {
            center_color.c.r = (center_color.c.r * tint->c.r) >> 7;
            center_color.c.g = (center_color.c.g * tint->c.g) >> 7;
            center_color.c.b = (center_color.c.b * tint->c.b) >> 7;
        }
    }

    rect = rect_bytes;
    band = (ShadedQuadCommand *)cmd;
    band->command.code = 0x38;
    top_edge = *(u32 *)edge_color;
    top_center = center_color.word;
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
    middle->color = center_color.word;
    middle->x = rect->x;
    middle->y = rect->y + rect->h / 4;
    middle->width = rect->w;
    middle->height = rect->h / 2;

    cmd += sizeof(ColorCommand);
    band = (ShadedQuadCommand *)cmd;
    band->command.code = 0x38;
    bottom_center = center_color.word;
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
