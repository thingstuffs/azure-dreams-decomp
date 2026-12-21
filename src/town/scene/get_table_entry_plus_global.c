#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit/flag_test_imports.h"



/* Returns the selected table entry's value plus the global offset after updating state. */
s32 get_table_entry_plus_global(void) {
    s32 selectedIndex;
    s32 entryValue;

    func_80000754(1);
    selectedIndex = scene_table_query_selected_index;
    entryValue = scene_table_query_entry_offsets[selectedIndex * 4];
    func_80000858(selectedIndex, 1);
    func_800006C4(1);
    return entryValue + scene_table_query_entry_base[0];
}
