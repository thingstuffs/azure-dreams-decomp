#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene/clinic_scene_data.h"

/* Makes the object sets of this scene the active ones. */
void point_shared_buffer_at_data(void) { clinic_active_sets = clinic_object_sets; }
