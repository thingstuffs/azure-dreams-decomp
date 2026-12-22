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


/* Initializes town resources and stores their pointers in the runtime. */
void init_object_set_runtime_pointers(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    s16 *position;
    TownResourceContext *runtime;

    position = scene_dependency_ids;
    update_dependent_entry_ids(scene_dependency_ids[0], position[1], position[2]);
    initialize_active_event_data();
    build_object_set_and_select_lists(active_object_sets, scene_object_set_work_buffer, scene_object_select_list);
    runtime = town_scene_root;
    runtime->spawn_entries = scene_object_set_work_buffer;
    runtime->resources = scene_object_image_data;
    runtime->cache_buffer = &town_map_cache_buffer;
}
