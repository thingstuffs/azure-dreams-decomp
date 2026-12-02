#include "common.h"
#include "engine/texture.h"
#include "slus/display_commands.h"

/* Builds the two-colour panel list for a rectangle (a PanelRectangleCommands: the halves' colours are
 * swapped) and returns its base. The callers place the list inside several kinds of menu record, so the
 * list arrives untyped; the builder walks it command by command, converting the cursor at each command. */
void *build_panel_rectangle_packets(void *cursor, const RECT *rect)
{
    DrawModeCommand *mode = cursor;
    ShadedQuadCommand *half;
    s16 span;
    s32 half_span;

    mode->opcode = 0x81;
    mode->tpage = 0x10;
    mode->dither = 0;

    cursor = mode + 1;
    half = (ShadedQuadCommand *)cursor;

    half->command.code = 0x3A;
    half->command.color = 0x201808;
    half->colors.vertex1_color = 0x602820;
    half->colors.vertex2_color = 0x201808;
    half->colors.vertex3_color = 0x602820;

    span = rect->w;
    half_span = span / 2;
    half->command.width = half_span;
    half->command.height = rect->h;
    half->command.x = rect->x;
    half->command.y = rect->y;

    cursor = half + 1;
    half = (ShadedQuadCommand *)cursor;

    half->command.code = 0x3A;
    half->command.color = 0x602820;
    half->colors.vertex1_color = 0x201808;
    half->colors.vertex2_color = 0x602820;
    half->colors.vertex3_color = 0x201808;
    half->command.width = half_span;
    half->command.height = rect->h;
    half->command.x = rect->x + half_span;
    half->command.y = rect->y;

    cursor = half + 1;
    mode = (DrawModeCommand *)cursor;

    mode->dither = 1;
    mode->opcode = 0x81;
    mode->tpage = 0x10;

    /* back over the two halves (two slots each) and the opening draw mode */
    return mode - 5;
}
