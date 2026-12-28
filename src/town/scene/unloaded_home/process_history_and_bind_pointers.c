#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/flags/call_reset_dispatch_state_flags_g01229.h"
#include "town/scene/event/active_entry_data.h"
#include "town/scene/paired_scene_data.h"


/* Process the history entries, activate the third object sets and point scene_progress_event_entry at event entry 1. */
void process_history_and_bind_pointers(void) {
    TownResourceContext *base;

    process_history_entries_by_mode();
    base = town_scene_root;
    paired_scene_active_object_sets = paired_scene_third_object_sets;
    scene_progress_event_entry = &base->event_data[1];
}
