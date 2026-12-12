#include "common.h"

#include "engine/menu.h"
#include "slus/data.h"

/* Set 17 objects' data pointers using table-selected groups and 12-byte entries. */
void assign_menu_object_data_pointers(MenuSelectionWidgets *widgets, DisplayPositionWords **group_bases)
{
    s32 object_index;
    u32 entry_index;
    u32 group_index;

    object_index = 0;
    do {
        entry_index = menu_object_pointer_order[object_index];
        group_index = entry_index / 21;

        widgets->rows[object_index]->vector = &group_bases[(u8)group_index][(u8)(entry_index - group_index * 21)];
        object_index++;
    } while (object_index < SELECTION_ROW_COUNT);
}
