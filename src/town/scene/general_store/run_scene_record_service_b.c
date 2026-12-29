#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/record_services.h"
#include "town.h"

void change_map_to_town_from_fur_shop(void) {
    town_scene_root->services->change_map(&fur_shop_exit_map_change_input);
}
