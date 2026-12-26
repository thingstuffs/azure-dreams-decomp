#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/data.h"
/* Register scene_command_records with the scene and keep the handle it returns. */
struct ObjectNodeHeader *register_command_records(void)
{
    init_sequential_command_records(scene_command_records);
    return scene_command_shop_handle = town_scene_root->services->open_shop(0, 0, 0, scene_command_records);
}
