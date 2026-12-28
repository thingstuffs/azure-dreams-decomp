#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/state_data.h"
#include "town/scene/flags.h"

void clear_current_progress_state(void) {
    town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
}
