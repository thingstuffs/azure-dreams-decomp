#include "common.h"
#include "town/scene/shop_entry_buffer.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/data.h"
#include "town/scene/motion/coordinate_entries.h"
#include "town/scene.h"
#include "town/shop.h"


/* Prepares the shared entry buffer for the shop service and saves its result in scene_registered_entry_handle. */
struct ObjectNodeHeader *prepare_and_register_entry_buffer(void) {
    clear_bytes(scene_shop_item_entries, 0x100);
    copy_and_terminate_coordinate_entries(scene_shop_item_entries);
    return scene_registered_entry_handle = town_scene_root->services->open_shop(0, 1, 2, scene_shop_item_entries);
}
