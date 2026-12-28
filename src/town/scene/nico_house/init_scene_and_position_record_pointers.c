#include "town/data.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/position_entries.h"
#include "town/scene/nico_house_scene_data.h"





/* Sets up Nico's house: its object sets and its default script. */
void init_nico_house_sets_and_default_script(void) {
    nico_house_active_sets = nico_house_object_sets;
    town_scene_root->position->default_script = nico_house_default_script;
}
