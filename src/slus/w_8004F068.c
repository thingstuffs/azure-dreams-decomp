#include "common.h"
#include "slus.h"
#include "slus/display_commands.h"
#include "slus/data.h"

/* Build the menu backdrop's other corner glow: build_menu_backdrop_corner_glow's quarter-ellipse fan mirrored in x
 * (flag 1), then the additive draw-mode command that ends the list.  Returns the next command slot. */
void *build_menu_backdrop_corner_glow_mirrored(void *cursor)
{
    EllipseGlowCommands *glow = cursor;
    DrawModeCommand *draw_mode;
    s32 center_color, extent, edge_color;

    /* The mirrored corner preset stores centre colour, extent and edge colour in three adjacent words. */
    glow->fan.opcode = 0xB0;
    extent = object_header_c_default_word_08.value;
    glow->fan.extent = extent;
    center_color = object_header_c_default_word_04.value;
    edge_color = object_header_c_default_word_0c.value;
    glow->fan.opcode |= 2;
    glow->fan.flags |= 0x61;
    glow->fan.center_color = center_color;
    glow->fan.edge_color = edge_color;

    cursor = &glow->draw_mode;
    draw_mode = cursor;
    draw_mode->opcode = 0x81;
    draw_mode->tpage = 0x20;
    draw_mode->dither = 1;
    draw_mode->flags |= 0x80;

    return draw_mode + 1;
}
