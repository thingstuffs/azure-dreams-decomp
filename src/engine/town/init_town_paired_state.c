#include "common.h"

#include "engine/town.h"
#include "town/map/state.h"


/* Initialize the town camera and secondary view and clear the gray command. */
void init_town_paired_state(void) {
    initialize_town_camera_states();
}
