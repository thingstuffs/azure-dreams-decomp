#include "common.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/display_commands.h"
#include "sdk/libgpu.h"

/* Build the menu backdrop's full-ellipse glow: a shaded ellipse fan, then the additive draw-mode command
 * (no dithering) that ends the list.  Returns the next command slot. */
CommandSlot *build_ellipse_glow_commands(CommandSlot *slot) {
    s32 center_color;
    s32 edge_color;

    /* The full ellipse preset stores centre colour, extent and edge colour in three adjacent words. */
    slot->fan.opcode = DISPLAY_SHADED_ELLIPSE;
    slot->fan.extent = ellipse_glow_extent[0];
    center_color = ellipse_glow_center_color[0];
    edge_color = ellipse_glow_edge_color[0];
    slot->fan.opcode |= GPU_CODE_SEMI_TRANS;
    slot->fan.center_color = center_color;
    slot[1].colors.vertex1_color = edge_color;

    slot += DISPLAY_SHADED_SLOTS;
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = GPU_DITHER_OFF;
    slot->mode.flags |= DISPLAY_LAST;
    return slot + 1;
}
