#include "slus/map_state.h"
#include "town/map.h"
#include "town/scene/map_display_data.h"

/* Creates the display entries for the first row matching the active map. */
void build_display_entries_for_map_state(void)
{
    MapDisplayEntry *entry;
    s32 i;

    for (i = 0; map_display_entries[i].map_index != -1; i++) {
        entry = &map_display_entries[i];
        if (map_runtime_state.map_index == entry->map_index) {
            create_two_text_display_entries(entry->text, entry->position_offset);
            return;
        }
    }
}
