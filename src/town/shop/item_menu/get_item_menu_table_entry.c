#include "common.h"
#include "town/shop/item.h"


/* Return the item menu label for the given entry ID. */
char *get_item_menu_table_entry(s32 index) {
    return item_menu_entry_labels[index];
}
