#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/flags.h"



/* Sets the state of the town's progress total entry to 0. */
void clear_total_progress_state(void) {
    town_scene_root->event_data[TOWN_PROGRESS_TOTAL_ENTRY].progress.state = 0;
}
