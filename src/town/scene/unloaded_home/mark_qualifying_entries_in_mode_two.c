#include "common.h"
#include "script_symbols.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/indexed_values_data.h"

#include "town/map/variant_data.h"
#include "town/scene/player_home/spawn_lists_and_rank_offsets.h"

/* In mode 2, set bitmap_bit to 0x400 for enabled spawns 1-7 that are selected or always marked. For always-marked
 * spawns also mark 8 for spawn 1, otherwise 9. */
s32 mark_qualifying_entries_in_mode_two(void) {
    s32 entry_index;
    TownIndexedValueRecord *source_entry;
    TownSpawnEntry *dest_entry;
    TownSpawnEntry *entries;

    if (scene_update_state == HOME_UPDATE_MARK_CHOICE) {
        entries = choice_spawn_entries;
        for (entry_index = 1; entry_index < 8; entry_index++) {
            source_entry = &town_indexed_values[entry_index];
            dest_entry = &entries[entry_index];
            if (get_script_flag_mask(source_entry->flag) != 0) {
                if (source_entry->always_mark != 0) {
                    dest_entry->bitmap_bit = F_sbs01_pad11;
                    if (entry_index == 1) {
                        entries[HOME_SPAWN_FIRST_COMPANION].bitmap_bit = F_sbs01_pad11;
                    } else {
                        entries[HOME_SPAWN_OTHER_COMPANION].bitmap_bit = F_sbs01_pad11;
                    }
                } else if (scene_choice_index == entry_index) {
                    dest_entry->bitmap_bit = F_sbs01_pad11;
                }
            }
        }
        return 0;
    }
    return 1;
}
