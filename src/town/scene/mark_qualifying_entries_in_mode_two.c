#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/indexed_values_data.h"

#include "town/map/variant_data.h"

extern TownSpawnEntry D_80016608[];

/* Marks qualifying entries and their associated state with 0x400 in mode 2. */
s32 mark_qualifying_entries_in_mode_two(void)
{
    s32 entry_index;
    TownIndexedValueRecord *source_entry;
    TownSpawnEntry *dest_entry;
    TownSpawnEntry *entries;

    if (scene_update_state == 2) {
        entries = D_80016608;
        for (entry_index = 1; entry_index < 8; entry_index++) {
            source_entry = &town_indexed_values[entry_index];
            dest_entry = &entries[entry_index];
            if (get_script_flag_mask(source_entry->flag) != 0) {
                if (source_entry->condition != 0) {
                    dest_entry->bitmap_bit = 0x400;
                    if (entry_index == 1) {
                        entries[8].bitmap_bit = 0x400;
                    } else {
                        entries[9].bitmap_bit = 0x400;
                    }
                } else if (scene_choice_index == entry_index) {
                    dest_entry->bitmap_bit = 0x400;
                }
            }
        }
        return 0;
    }
    return 1;
}
