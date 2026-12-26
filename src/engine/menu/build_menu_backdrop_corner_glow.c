#include "common.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/display_commands.h"

/* Build one of the menu backdrop's two corner glows (update_menu_backdrop_variant shows this one or the
 * mirrored list of build_menu_backdrop_corner_glow_mirrored): a shaded quarter-ellipse fan, then the additive draw-mode
 * command that ends the list.  Returns the next command slot. */
CommandSlot *build_menu_backdrop_corner_glow(CommandSlot *slot)
{
    s32 center_color;
    s32 edge_color;

    /* The corner preset stores centre colour, extent and edge colour in three adjacent words. */
    slot->fan.opcode = DISPLAY_SHADED_ELLIPSE;
    slot->fan.extent = object_header_b_default_word_08[0];
    center_color = object_header_b_default_word_04[0];
    edge_color = object_header_b_default_word_0c[0];
    slot->fan.opcode |= GPU_CODE_SEMI_TRANS;
    slot->fan.flags |= DISPLAY_QUARTER_ELLIPSE | DISPLAY_64_SEGMENTS;
    slot->fan.center_color = center_color;
    slot[1].colors.vertex1_color = edge_color;

    slot += 2;
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = 0x20;
    slot->mode.dither = 1;
    slot->mode.flags |= DISPLAY_LAST;
    return slot + 1;
}
