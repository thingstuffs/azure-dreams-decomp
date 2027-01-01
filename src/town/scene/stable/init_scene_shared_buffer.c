#include "town/data.h"
#include "common.h"
#include "modules/town_ovl_4d9100.h"
#include "town/scene/sbs44_scene_data.h"

/* Installs the object-set table of the scene. */

void install_sbs44_object_sets(void) { sbs44_active_object_sets = scene_initial_object_set_data; }
