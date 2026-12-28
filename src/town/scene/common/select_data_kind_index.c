#include "town/scene/event.h"
#include "town/scene/sbs27_scene_data.h"

/* Stores sbs27_object_sets in sbs27_active_object_sets. */
void install_sbs27_object_sets(void) { sbs27_active_object_sets = sbs27_object_sets; }
