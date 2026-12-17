#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Return a pointer to scene_entry_e_resource. */
s32 *get_scene_entry_data_e(void) {
    return &scene_entry_e_resource;
}
