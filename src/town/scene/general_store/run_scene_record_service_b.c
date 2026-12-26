#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/record_services.h"
#include "town.h"

void run_scene_record_service_b(void) {
    town_scene_root->services->change_map(&fur_shop_map_change_input);
}
