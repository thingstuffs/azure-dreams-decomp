#include "common.h"
#include "engine/menu.h"
#include "town/shop/item.h"


/* Build the outline and gradient fill for the item menu row panel. */
void init_item_menu_sub_record_pair(struct OutlinedGradientCommands *commands) {
    init_packet_pair_and_gradient(commands, &item_menu_gradient_panel_rectangle);
}
