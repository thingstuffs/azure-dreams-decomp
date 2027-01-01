#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "town/scene/progress_data.h"

/* Deduct the payment. Once the total reaches the price, place an order for the fountain on its lot. */
void pay_progress_step_and_build_land(void) {
    GameState *game;

    game = town_scene_root->town_state;
    game->town_money -= fountain_payment;
    if (check_fountain_price_reached() != 0) {
        town_scene_root->services->BuildLandBuilding(TOWN_LOT_FOUNTAIN,
                                                     TOWN_BUILDING_FOUNTAIN);
    }
}
