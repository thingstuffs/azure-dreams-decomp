#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "town/data.h"
#include "town/scene/motion/coordinate_entries.h"
#include "town/scene.h"
#include "town/shop.h"


extern s8 D_80019440[];

/* Prepares the shared entry buffer for the shop service and saves its result in scene_registered_entry_handle. */
s32 prepare_and_register_entry_buffer(void) {
    clear_bytes(D_80019440, 0x100);
    copy_and_terminate_coordinate_entries(&D_80019440);
    return scene_registered_entry_handle = town_scene_root->services->open_shop(0, 1, 2, &D_80019440);
}
