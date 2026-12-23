#include "common.h"
#include "engine/graphics.h"
#include "slus/data.h"
#include "slus/display_commands.h"
#include "sdk/memory.h"

/* Builds a tinted rectangle with gradient top and bottom bands (a GradientRectCommands list) and returns
 * its base. The callers supply the destination inside their own records. */
ColorCommand *build_tinted_gradient_rect(ColorCommand *command, const RECT *rect_bytes, const SpriteColor *tint)
{
    CVECTOR edge;
    SpriteColor center;
    ShadedQuadCommand *band;
    ColorCommand *middle;
    DrawModeCommand *mode;
    s32 outer;
    s32 inner;
    s32 bottom_inner;
    s32 bottom_outer;

    memcpy(&edge, gradient_rectangle_edge_color, sizeof(edge));
    memcpy(&center, gradient_rectangle_center_color, sizeof(center));
    bzero(command, 0x14);
    if ((tint->word & 0xFFFFFF) != COLOR_NEUTRAL) {
        edge.r = (edge.r * tint->c.r) >> 7;
        edge.g = (edge.g * tint->c.g) >> 7;
        edge.b = (edge.b * tint->c.b) >> 7;
    }
    if ((tint->word & 0xFFFFFF) != COLOR_NEUTRAL) {
        center.c.r = (center.c.r * tint->c.r) >> 7;
        center.c.g = (center.c.g * tint->c.g) >> 7;
        center.c.b = (center.c.b * tint->c.b) >> 7;
    }
    band = (ShadedQuadCommand *)command;
    band->command.code = 0x38;
    outer = *(s32 *)&edge;
    inner = center.word;
    band->command.color = outer;
    band->colors.vertex1_color = outer;
    band->colors.vertex2_color = inner;
    band->colors.vertex3_color = inner;
    band->command.x = rect_bytes->x;
    band->command.y = rect_bytes->y;
    band->command.width = rect_bytes->w;
    band->command.height = rect_bytes->h / 4;
    command += 2;
    middle = command;
    middle->code = 0x28;
    middle->color = center.word;
    middle->x = rect_bytes->x;
    middle->y = rect_bytes->y + rect_bytes->h / 4;
    middle->width = rect_bytes->w;
    middle->height = rect_bytes->h / 2;
    command++;
    band = (ShadedQuadCommand *)command;
    band->command.code = 0x38;
    bottom_inner = center.word;
    bottom_outer = *(s32 *)&edge;
    band->command.color = bottom_inner;
    band->colors.vertex1_color = bottom_inner;
    band->colors.vertex2_color = bottom_outer;
    band->colors.vertex3_color = bottom_outer;
    band->command.x = rect_bytes->x;
    band->command.y = rect_bytes->y + rect_bytes->h / 4 + rect_bytes->h / 2;
    band->command.width = rect_bytes->w;
    band->command.height = rect_bytes->h - rect_bytes->h / 4 - rect_bytes->h / 2;
    command += 2;
    mode = (DrawModeCommand *)command;
    mode->opcode = 0x81;
    mode->tpage = 0x10;
    mode->dither = 1;
    mode->flags |= 0x80;
    return command - 5;
}
