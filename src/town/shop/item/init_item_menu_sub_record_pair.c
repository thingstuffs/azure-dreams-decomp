#include "common.h"
#include "engine/menu.h"
#include "town/shop/item.h"


/* Initialize the packet pair using the shop rectangle. */
void init_item_menu_sub_record_pair(void *data) {
    init_packet_pair_and_gradient(data, &item_menu_gradient_panel_rectangle);
}
