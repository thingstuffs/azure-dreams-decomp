#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene/flags.h"
#include "town/scene/event.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "town/map/variant_data.h"
#include "shared/town_root.h"
#include "town/data.h"
#include "town/scene/object/active_sets.h"


/* Update scene flags, initialize the town map and build its spawn and selection lists. Attach the spawn, resource
 * and cache buffers to the scene. */
void init_object_set_runtime_pointers(void) {
    s16 *dependency_ids;
    TownResourceContext *runtime;

    dependency_ids = scene_dependency_ids;
    update_dependent_script_flags(scene_dependency_ids[0], dependency_ids[1], dependency_ids[2]);
    init_town_map_sets_building_and_doors();
    build_object_set_and_select_lists(active_object_sets, scene_object_set_work_buffer, scene_object_select_list);
    runtime = town_scene_root;
    runtime->spawn_entries = scene_object_set_work_buffer;
    runtime->resources = scene_object_image_data;
    runtime->cache_buffer = &town_map_cache_buffer;
}
