#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/data.h"

/* Add the scene price to the player's town money. */
void add_scene_price_to_money(void) {
    town_scene_root->town_state->town_money += scene_price;
}
