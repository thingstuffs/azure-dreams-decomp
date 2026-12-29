#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

/* Settles flag pair 1, may set a step flag for the selected row, reports the scene number and returns the row's value
 * plus the table base. */
s32 propagate_flag_pair_and_get_based_entry_offset(void) {
    s32 selectedIndex;
    s32 entry_offset;

    propagate_indexed_flag_pair(1);
    selectedIndex = scene_table_query_selected_index;
    entry_offset = scene_table_query_entry_offsets[selectedIndex * 4];
    set_flag_278_if_entry_bit_0(selectedIndex, 1);
    print_selection_trace(1);
    return entry_offset + scene_table_query_entry_base[0];
}
