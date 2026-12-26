#include "common.h"
#include "town/scene/state_data.h"

/* Race tickets: goes to the previous runner number. */
void select_previous_race_runner(void) {
    scene_selection_index--;
}
