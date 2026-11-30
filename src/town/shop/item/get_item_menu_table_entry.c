#include "common.h"
#include "town/shop/item.h"


/* Returns the table entry at the given index. */
char *get_item_menu_table_entry(s32 index) {
    return D_800D156C[index];
}
