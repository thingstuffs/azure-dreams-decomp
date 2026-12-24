#include "common.h"
#include "engine/scene.h"
#include "town/scene/resource.h"

#include "town/scene/resource_request_data.h"
#include "town/data.h"

/* Process both global objects with file_load_com, then call reserve_twch_load with 3. */
void load_global_movie_resources(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    file_load_com(&town_scene_resource_descriptor);
    file_load_com(&town_map_kind_5_default_resource);
    reserve_twch_load(3);
}
