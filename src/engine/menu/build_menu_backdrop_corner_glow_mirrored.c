#include "common.h"
#include "slus.h"
#include "slus/display_commands.h"
#include "slus/data.h"
#include "sdk/libgpu.h"

/* Build the menu backdrop's other corner glow: build_menu_backdrop_corner_glow's quarter-ellipse fan mirrored in x
 * (flag 1), then the additive draw-mode command that ends the list.  Returns the next command slot. */
CommandSlot *build_menu_backdrop_corner_glow_mirrored(CommandSlot *slot)
{
    s32 center_color, extent, edge_color;

    /* The mirrored corner preset stores centre colour, extent and edge colour in three adjacent words. */
    slot->fan.opcode = DISPLAY_SHADED_ELLIPSE;
    extent = mirrored_corner_glow_extent.value;
    slot->fan.extent = extent;
    center_color = mirrored_corner_glow_center_color.value;
    edge_color = mirrored_corner_glow_edge_color.value;
    slot->fan.opcode |= GPU_CODE_SEMI_TRANS;
    slot->fan.flags |= DISPLAY_QUARTER_ELLIPSE | DISPLAY_64_SEGMENTS | DISPLAY_MIRROR_X;
    slot->fan.center_color = center_color;
    slot[1].colors.vertex1_color = edge_color;

    slot += DISPLAY_SHADED_SLOTS;
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = GPU_DITHER_ON;
    slot->mode.flags |= DISPLAY_LAST;

    return slot + 1;
}
