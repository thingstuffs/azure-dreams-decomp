#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

/* The same steps as read_selected_table_value, for the builds that add a base to the value. The step flag belongs to the editor:
 * the call sets 0x278 in this one and 0x107 in the other. */
s32 get_table_entry_plus_global(void) {
    s32 selectedIndex;
    s32 entryValue;

    propagate_indexed_flag_pair(1);
    selectedIndex = scene_table_query_selected_index;
    entryValue = scene_table_query_entry_offsets[selectedIndex * 4];
    set_flag_278_if_entry_bit_0(selectedIndex, 1);
    print_scene_sequence_number_sno(1);
    return entryValue + scene_table_query_entry_base[0];
}
