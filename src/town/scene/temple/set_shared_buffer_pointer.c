#include "town/data.h"
#include "town/scene/data_access.h"
#include "common.h"

#include "town/scene.h"
/* Stores scene_price_object_set_data in scene_price_active_sets. */
#include "modules/town_ovl_5ff1d0.h"

void set_shared_buffer_pointer(void) { scene_price_active_sets = scene_price_object_set_data; }
