#include "town/data.h"
#include "common.h"
#include "engine/texture.h"
#include "slus/display_commands.h"
#include "town/shop/item.h"


/* Builds the item menu's two-colour panel and marks its closing command as the last. */
void initialize_item_menu_panel_rectangle(void *record) {
    PanelRectangleCommands *panel = record;

    build_panel_rectangle_packets(panel, &item_menu_panel_rectangle);
    panel->end.flags |= 0x80;
}
