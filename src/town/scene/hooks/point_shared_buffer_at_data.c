#include "common.h"
#include "m2c_compat.h"
#include "town/scene/hooks.h"
#include "town/scene/clinic_scene_data.h"

/* Stores D_80017EFC in D_80017FC0. */
void point_shared_buffer_at_data(void) { D_80017FC0 = D_80017EFC; }
