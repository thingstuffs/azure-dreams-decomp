#include "common.h"
#include "engine/graphics.h"
#include "slus/data.h"
#include "slus/display_commands.h"
#include "sdk/memory.h"

/* Builds a tinted rectangle with gradient top and bottom bands (a GradientRectCommands list) and returns
 * its base. The callers supply the destination inside their own records. */
CommandSlot *build_tinted_gradient_rect(CommandSlot *command, const RECT *rect_bytes, const SpriteColor *tint)
{
    CVECTOR edge;
    SpriteColor center;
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
    command->color.code = GPU_POLY_G4;
    outer = *(s32 *)&edge;
    inner = center.word;
    command->color.color = outer;
    command[1].colors.vertex1_color = outer;
    command[1].colors.vertex2_color = inner;
    command[1].colors.vertex3_color = inner;
    command->color.x = rect_bytes->x;
    command->color.y = rect_bytes->y;
    command->color.width = rect_bytes->w;
    command->color.height = rect_bytes->h / 4;
    command += 2;
    command->color.code = GPU_POLY_F4;
    command->color.color = center.word;
    command->color.x = rect_bytes->x;
    command->color.y = rect_bytes->y + rect_bytes->h / 4;
    command->color.width = rect_bytes->w;
    command->color.height = rect_bytes->h / 2;
    command++;
    command->color.code = GPU_POLY_G4;
    bottom_inner = center.word;
    bottom_outer = *(s32 *)&edge;
    command->color.color = bottom_inner;
    command[1].colors.vertex1_color = bottom_inner;
    command[1].colors.vertex2_color = bottom_outer;
    command[1].colors.vertex3_color = bottom_outer;
    command->color.x = rect_bytes->x;
    command->color.y = rect_bytes->y + rect_bytes->h / 4 + rect_bytes->h / 2;
    command->color.width = rect_bytes->w;
    command->color.height = rect_bytes->h - rect_bytes->h / 4 - rect_bytes->h / 2;
    command += 2;
    command->mode.opcode = DISPLAY_DRAW_MODE;
    command->mode.tpage = 0x10;
    command->mode.dither = 1;
    command->mode.flags |= DISPLAY_LAST;
    return command - 5;
}
