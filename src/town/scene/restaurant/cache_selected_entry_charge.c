#include "common.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/data.h"


/* Stores the current progress entry's dish row and charge as the selected dish and scene charge, and returns the
 * charge. */
s32 cache_selected_entry_charge(void) {
    TownProgressEntry *selected_record; /* this scene's charge entry: the charge in value, the row in event_index */

    selected_record = town_scene_root->event_data + town_scene_root->entry_index;
    selected_dish_index = selected_record->progress.event_index;
    scene_charge = selected_record->progress.value;
    return selected_record->progress.value;
}
