#include "common.h"
#include "town/scene.h"
#include "town/scene/small_scene_data.h"


/* Reset the byte pointer to the start of its buffer. */
void reset_byte_pointer(void) {
    small_scene_11_active_object_sets = small_scene_11_object_sets;
}
