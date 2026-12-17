#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Returns the address of scene_entry_b_resource. */
s32 *get_scene_entry_data_b(void) {
    return &scene_entry_b_resource;
}
