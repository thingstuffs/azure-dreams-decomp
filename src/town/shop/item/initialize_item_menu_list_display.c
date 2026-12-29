#include "common.h"
#include "town/shop/item.h"

/* Initialize a list object's configuration, position, and display entries. */
void initialize_item_menu_list_display(ItemMenuTransition *transition, ObjectNodeHeader *owner, s32 item_index, s32 entryCount, s32 x, s32 y, u8 *entryIds) {
    initialize_item_menu_record_fields(transition, owner, item_index, entryCount, entryIds);
    init_item_menu_list_position(&transition->motion, &transition->position_links, &transition->display, &transition->display_position, x, y);
    initialize_item_menu_list_entries(transition);
}
