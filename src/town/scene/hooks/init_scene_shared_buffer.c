#include "town/data.h"
#include "common.h"
#include "town/scene/hooks/invoke_callback_and_set_shared_pointer_second.h"

extern void *D_8001766C;
/* Stores scene_initial_object_set_data in D_8001766C. */
#include "modules/town_ovl_4d9100.h"

void init_scene_shared_buffer(void) { D_8001766C = &scene_initial_object_set_data; }
