#include "town/data.h"
#include "common.h"
#include "town/scene/hooks.h"
void capture_global_entry_value(void) { scene_capture_installed_sets = scene_capture_object_set_data; }
