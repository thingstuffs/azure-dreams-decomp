/* Relinked copy of town/get_table_entry_plus_global (get_table_entry_plus_global.c); retail differs only at relocation sites. */
#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Returns the selected table entry's value plus the global offset after updating state. */
s32 get_selected_table_value_plus_offset(void) {
    s32 selectedIndex;
    s32 entryValue;

    func_800007F0(1);
    selectedIndex = devkit_scene_list_cursor_index;
    entryValue = devkit_scene_selected_entry_offsets[selectedIndex * 4];
    post_code_107_if_entry_bit_0(selectedIndex, 1);
    func_80000760(1);
    return entryValue + devkit_scene_selected_entry_base[0];
}
