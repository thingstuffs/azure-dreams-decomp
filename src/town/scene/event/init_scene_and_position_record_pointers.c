#include "town/data.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/position_entries.h"
#include "town/scene/nico_house_scene_data.h"





/* Initializes the global and current record's data pointers. */
void init_scene_and_position_record_pointers(void) {
    nico_house_active_sets = nico_house_object_sets;
    town_scene_root->position->default_script = nico_house_default_script;
}
