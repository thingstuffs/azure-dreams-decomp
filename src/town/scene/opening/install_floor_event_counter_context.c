#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene.h"
#include "town/data.h"

void install_birth_floor_script_and_rain_step(void) {
    birth_step_data_slot = birth_floor_step_data;
    town_scene_root->position->default_script = birth_floor_event_default_script;
    town_scene_root->event_data[town_scene_root->entry_index].next_step = begin_town_rain_step;
}
