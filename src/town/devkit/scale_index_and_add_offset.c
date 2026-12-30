#include "common.h"
#include "town/devkit.h"

/* Turn the number of the scene resource into the address of its eight-byte table entry. */
void scale_index_and_add_offset(void) {
    devkit_scene_resource_entry[0] =
        (devkit_scene_resource_entry[0] * 8) + devkit_scene_overlay_work.packed_index_offset;
}
