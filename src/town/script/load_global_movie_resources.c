#include "common.h"
#include "engine/scene.h"
#include "town/scene/resource.h"

#include "town/scene/resource_request_data.h"
#include "town/data.h"

/* Process both global objects with file_load_com, then call reserve_twch_load with 3. */
void reload_town_files_and_reserve_character_3(void) {
    file_load_com(&town_scene_resource_descriptor);
    file_load_com(&town_map_kind_5_default_resource);
    reserve_twch_load(3);
}
