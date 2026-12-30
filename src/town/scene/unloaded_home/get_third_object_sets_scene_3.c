#include "common.h"
#include "town/scene.h"
#include "town/scene/paired_scene_data.h"


/* Returns a pointer to paired_scene_third_object_sets. */
SceneObjectSet *get_third_object_sets(void) {
    return paired_scene_third_object_sets;
}
