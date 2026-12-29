#include "common.h"
#include "town/map.h"
#include "town/map/sound_selection_g00648.h"

/* Return the index of the matching value or the terminating zero in the entry table. */
s32 find_sound_entry_or_terminator_index(s32 map_index) {
    s32 entry_index;

    for (entry_index = 0; map_sound_settings[entry_index].map_index != 0; entry_index++) {
        if (map_sound_settings[entry_index].map_index == map_index) {
            break;
        }
    }
    return entry_index;
}
