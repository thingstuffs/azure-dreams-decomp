#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Takes the first of entries 1 to 7 whose flag is set and not yet selected: sets its selected flag and returns its
 * index, or 0 if none. */
s32 find_first_enabled_paired_entry(void) {
    s32 entry_index;
    TownIndexedValueRecord *entry;
    TownIndexedValueRecord *table_base;

    table_base = town_selection_records;
    for (entry_index = 1; entry_index < 8; entry_index++) {
        entry = &table_base[entry_index];
        if ((get_script_flag_mask(entry->flag) != 0) && (get_script_flag_mask(entry->selected_flag) ==
                                                         0)) {
            set_script_flag_bit(entry->selected_flag);
            return entry_index;
        }
    }
    return 0;
}
