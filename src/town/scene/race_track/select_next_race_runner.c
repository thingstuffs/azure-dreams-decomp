#include "common.h"
#include "town/scene/state_data.h"
#include "town.h"

/* Race tickets: goes to the next runner number. */
void select_next_race_runner(void) {
    scene_selection_index++;
}
