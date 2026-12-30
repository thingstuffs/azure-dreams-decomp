#include "town/scene/common/carried_item_list.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/scene/service.h"
#include "town/shop/object.h"

/* Append the fixed item record of the square to the town items. */
void append_global_town_item(void) {
    append_town_item(&square_scene_sale_item);
}
