#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/data.h"
#include "town/shop/grid_menu.h"
/* Opens the meal menu; keeps and returns its handle. */
struct ObjectNodeHeader *open_meal_menu_shop(void) {
    init_fifteen_meal_items(scene_command_records);
    return scene_command_shop_handle = town_scene_root->services->open_shop(0, SHOP_PRICE_BUY, 0,
                                                                            scene_command_records);
}
