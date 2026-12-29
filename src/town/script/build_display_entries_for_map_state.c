#include "slus/map_state.h"
#include "town/map.h"
#include "town/scene/map_display_data.h"

/* Create a fading text banner using the text and position offset from the first row matching the active map. */
void build_display_entries_for_map_state(void)
{
    MapDisplayEntry *entry;
    s32 i;

    for (i = 0; map_display_entries[i].map_index != -1; i++) {
        entry = &map_display_entries[i];
        if (map_runtime_state.map_index == entry->map_index) {
            create_fading_text_banner(entry->text, entry->position_offset);
            return;
        }
    }
}
