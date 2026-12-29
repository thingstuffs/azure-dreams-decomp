#include "common.h"
#include "town/scene/hooks/home_map_change_data.h"
#include "shared/town_root.h"
#include "town/scene/hooks.h"

#include "modules/town_ovl_3fe0d0_p00.h"

/* Change to the home map for the player's current house rank. */
void change_to_selected_home_map(void) {
    TownResourceContext **root = &town_scene_root;

    (*root)->services->change_map(home_map_change_destinations[(*root)->services->get_player_homerank(0)]);
}
