#include "common.h"
#include "town/shop/item.h"

/* Initialize a list object's configuration, position, and display entries. */
void init_item_menu_list_display(ItemMenuTransition *list_display, ObjectNodeHeader *owner, s32 item_index,
                                 s32 entryCount, s32 x, s32 y, u8 *entryIds) {
    init_item_menu_record_fields(list_display, owner, item_index, entryCount, entryIds);
    init_item_menu_list_position(&list_display->motion, &list_display->position_links, &list_display->display,
                                 &list_display->display_position, x, y);
    init_item_menu_list_entries(list_display);
}
