#include "common.h"
#include "engine/texture.h"
#include "slus/display_commands.h"
#include "town/shop/state.h"

/* Builds the status panel for the given height and marks its closing command as the last. */
void set_monster_status_panel_height(PanelRectangleCommands *panel, s32 height) {
    RECT rectangle;

    rectangle.x = 0xC6;
    rectangle.y = 6;
    rectangle.h = height;
    rectangle.w = 0x76;
    build_panel_rectangle_packets(panel->slots, &rectangle);
    panel->slots[PANEL_RECT_END_MODE_SLOT].mode.flags |= DISPLAY_LAST;
}
