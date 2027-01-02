#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"

/* Makes the object sets of this scene the active ones. */
SceneObjectSet *install_house_object_sets(void) { return uncle_house_active_sets = uncle_house_object_set_data; }
