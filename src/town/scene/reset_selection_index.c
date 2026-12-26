#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"

/* Race tickets: goes back to runner 1, the first number that run_scene_service_230_by_index shows. */
void select_first_race_runner(void) {
    scene_selection_index = 0;
}
