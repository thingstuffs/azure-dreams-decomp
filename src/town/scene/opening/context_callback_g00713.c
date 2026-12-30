#include "town/data.h"
/* Run the current birth event step, or install the initial sets, default script and floor step if none is pending. */
#include "town/scene/opening/birth_event_start_and_resume.h"
#include "town/scene.h"
#include "modules/town_ovl_3fe0d0_p00.h"

void run_entry_callback_or_default(s32 value0, s32 value1) {
    void (*next_step)(void) = town_scene_root->event_data[town_scene_root->entry_index].next_step;

    if (next_step == NULL) {
        install_entry_tables_and_next_step(value0, value1);
    } else {
        next_step();
    }
}

void install_entry_tables_and_next_step(s32 unused_a, s32 unused_b) {
    birth_active_sets = birth_initial_object_sets;
    town_scene_root->position->default_script = birth_default_script;
    town_scene_root->event_data[town_scene_root->entry_index].next_step = install_birth_floor_script_and_rain_step;
}
