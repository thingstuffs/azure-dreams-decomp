#include "town/data.h"
#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Makes the object sets of this scene the active ones. */
void initialize_scene_entry_data_a(void) {
    hospital_active_sets = hospital_object_sets;
}
