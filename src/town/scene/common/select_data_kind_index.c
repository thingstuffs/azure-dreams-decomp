#include "town/scene/event.h"
#include "town/scene/sbs27_scene_data.h"

/* Stores sbs27_object_sets in sbs27_active_object_sets. */
void select_data_by_kind_and_index(void) { sbs27_active_object_sets = sbs27_object_sets; }
