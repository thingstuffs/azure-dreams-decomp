#include "common.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/data.h"


/* Cache the selected record's index and value, then return its value. */
s32 cache_selected_entry_charge(void) {
    TownProgressEntry *selected_record; /* this scene's charge entry: the charge in value, the row in event_index */

    selected_record = town_scene_root->event_data + town_scene_root->entry_index;
    selected_scene_row_index = selected_record->progress.event_index;
    scene_charge = selected_record->progress.value;
    return selected_record->progress.value;
}
