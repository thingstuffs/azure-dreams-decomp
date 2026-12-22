#include "town/shop/object/lshop_g00008.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/scene/service.h"
#include "town/shop/object.h"

/* Append the fixed item record of the square to the town items. */
void append_global_town_item(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    append_town_item(&square_scene_service_050_record);
}
