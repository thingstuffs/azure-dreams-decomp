#include "common.h"
#include "town/scene/small_scene_data.h"


/* Initialize the first data pointer to small_scene_24_object_sets. */
void set_first_data_slot_pointer(void) {
    small_scene_24_active_object_sets = small_scene_24_object_sets;
}
