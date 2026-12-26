#include "slus/display_commands.h"

#include "common.h"
#include "sdk/libgpu_types.h"

s32 primitive_pair_secondary_color = 0x0098B8B8;
s32 primitive_pair_primary_color = 0x00586868;

#include "engine/graphics.h"

/* Fills two line primitives from a coordinate template using their separate colors; returns the next slot. */
void *fill_primitive_pair(ColorCommand *line, const RECT *rect)
{
    line->color = primitive_pair_primary_color;
    line->code = GPU_LINE_F3;
    line->x = rect->x;
    line->y = rect->y;
    line->width = rect->w;
    line->height = rect->h;

    line++;
    line->color = primitive_pair_secondary_color;
    line->code = GPU_LINE_F3;
    line->x = rect->x;
    line->y = rect->y;
    line->width = rect->w;
    line->height = rect->h;
    line->flags = DISPLAY_MIRROR_X | DISPLAY_MIRROR_Y;

    return line + 1;
}
