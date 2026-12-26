#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/state_data.h"
#include "town/scene/entry_requests.h"

void set_selected_entry_state_3(void) {
    town_scene_root->event_data[town_scene_root->entry_index].progress.state = 3;
}
