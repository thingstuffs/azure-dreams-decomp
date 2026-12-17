#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene/clinic_scene_data.h"

/* Stores clinic_shared_buffer_data in clinic_shared_buffer_pointer. */
void point_shared_buffer_at_data(void) { clinic_shared_buffer_pointer = clinic_shared_buffer_data; }
