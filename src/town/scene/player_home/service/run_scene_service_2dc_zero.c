#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Goes to the map that second_house_rank_map_table holds for the player's home rank. */
void change_map_to_second_house_from_home(void) {
    town_scene_root->services->chg_map_second_house_sel(0);
}
