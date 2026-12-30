#include "common.h"

#include "engine/menu.h"
#include "slus/data.h"
#include "engine/sprite.h"

/* Gives each selection row its vector: menu_object_pointer_order picks the group and the entry, 21 entries to a
 * group. */
void assign_menu_object_data_pointers(MenuSelectionWidgets *widgets, StorageVector **group_bases) {
    s32 object_index;
    u32 entry_index;
    u32 group_index;

    for (object_index = 0; object_index < SELECTION_ROW_COUNT; object_index++) {
        entry_index = menu_object_pointer_order[object_index];
        group_index = entry_index / MENU_VECTORS_PER_BANK;

        widgets->rows[object_index]->vector = &group_bases[(u8)group_index][(u8)(entry_index -
                                                                                 group_index * MENU_VECTORS_PER_BANK)];
    }
}
