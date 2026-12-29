#include "town/shop.h"

/* Fill the alternate storage display's ten icon parts. */
#include "town/menu/alternate_page_records_g00619.h"

void fill_paged_menu_slots(AlternateStorageOwner *menu) {
    ItemMenuInputObject *source = menu->source;

    fill_ten_paged_output_slots(&menu->parts[ITEM_PART_ICON_BASE], &source->groups[ITEM_MOVE_MENU_ITEMS], source->lists[ITEM_MOVE_MENU_ITEMS]);
}
