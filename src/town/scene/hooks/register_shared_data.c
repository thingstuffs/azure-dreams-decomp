#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_dispatch_data.h"
#include "town/scene/hooks.h"
#include "town/data.h"
#include "town.h"

/* Initialize the shared data, store the mode-2 callback result and return it to the calling script. */
struct ObjectNodeHeader *register_shared_data(void) {

    init_scene_entry_table_defaults(&weapon_shop_registered_scene_entries);

    return scene_registered_data_handle = town_scene_root->services->open_shop(0, 0, 2, &weapon_shop_registered_scene_entries);
}
