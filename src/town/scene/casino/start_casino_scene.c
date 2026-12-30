#include "town/scene/casino_scene_data.h"
#include "town/scene/casino/start_casino_scene.h"

/* Selects casino_object_sets and starts the casino minigame. */
void start_casino_scene(void) {
    casino_active_sets = casino_object_sets;
    town_scene_root->services->scr_func_sn_casino(0);
}
