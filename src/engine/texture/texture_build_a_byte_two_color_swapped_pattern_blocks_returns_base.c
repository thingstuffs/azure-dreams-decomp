#include "common.h"
#include "engine/texture.h"
#include "slus/display_commands.h"

/* Builds the two-colour panel list for a rectangle (a PanelRectangleCommands: the halves' colours are
 * swapped) and returns its first slot. */
CommandSlot *build_panel_rectangle_packets(CommandSlot *slot, const RECT *rect)
{
    s16 span;
    s32 half_span;

    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = 0x10;
    slot->mode.dither = 0;
    slot++;

    slot->color.code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;
    slot->color.color = 0x201808;
    slot[1].colors.vertex1_color = 0x602820;
    slot[1].colors.vertex2_color = 0x201808;
    slot[1].colors.vertex3_color = 0x602820;

    span = rect->w;
    half_span = span / 2;
    slot->color.width = half_span;
    slot->color.height = rect->h;
    slot->color.x = rect->x;
    slot->color.y = rect->y;
    slot += 2;

    slot->color.code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;
    slot->color.color = 0x602820;
    slot[1].colors.vertex1_color = 0x201808;
    slot[1].colors.vertex2_color = 0x602820;
    slot[1].colors.vertex3_color = 0x201808;
    slot->color.width = half_span;
    slot->color.height = rect->h;
    slot->color.x = rect->x + half_span;
    slot->color.y = rect->y;
    slot += 2;

    slot->mode.dither = 1;
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = 0x10;

    /* back over the two halves (two slots each) and the opening draw mode */
    return slot - 5;
}
