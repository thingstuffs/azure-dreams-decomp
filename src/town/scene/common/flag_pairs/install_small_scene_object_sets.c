#include "common.h"
#include "town/scene.h"
#include "town/scene/small_scene_data.h"


/* Makes the object sets of the scene the active ones. */
void install_small_scene_object_sets(void) {
    small_scene_active_object_sets = small_scene_object_sets;
}
