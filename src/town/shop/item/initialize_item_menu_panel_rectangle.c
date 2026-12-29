#include "town/data.h"
#include "common.h"
#include "engine/texture.h"
#include "slus/display_commands.h"
#include "town/shop/item.h"


/* Builds the item menu's two-colour panel and marks its closing command as the last. */
void initialize_item_menu_panel_rectangle(PanelRectangleCommands *panel) {
    build_panel_rectangle_packets(panel->slots, &item_menu_panel_rectangle);
    panel->slots[PANEL_RECT_END_MODE_SLOT].mode.flags |= DISPLAY_LAST;
}
