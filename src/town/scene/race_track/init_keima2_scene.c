#include "town/data.h"
#include "modules/town_ovl_4d9100.h"

/* Calls start_keima2_func, which starts the second keima game, and selects the initial object sets. */
void init_keima2_scene(void) {
    town_scene_root->services->start_keima2_func();
    keima2_active_object_sets = keima2_initial_object_sets;
}
