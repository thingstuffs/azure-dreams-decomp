#include "common.h"
#include "town/scene.h"
#include "town/scene/small_scene_data.h"


/* Point the first data slot at small_scene_22_object_sets. */
void set_first_data_slot_pointer(void) {
    small_scene_22_active_object_sets = small_scene_22_object_sets;
}
