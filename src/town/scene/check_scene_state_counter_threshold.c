#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"

/* Stores uncle_house_object_set_data in uncle_house_active_sets. */
void *bind_scene_pointer(void) { return uncle_house_active_sets = uncle_house_object_set_data; }
