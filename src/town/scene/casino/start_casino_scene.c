#include "town/scene/casino_scene_data.h"
#include "town/scene/start_casino_scene.h"

/* Select casino_initial_scene_data and invoke the state callback with zero. */
void start_casino_scene(void) {
    casino_current_scene_data = casino_initial_scene_data;
    town_scene_root->services->scr_func_sn_casino(0);
}
