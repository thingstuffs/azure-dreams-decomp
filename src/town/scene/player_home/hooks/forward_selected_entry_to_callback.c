#include "common.h"
#include "town/scene/hooks/home_map_change_data.h"
#include "shared/town_root.h"
#include "town/scene/hooks.h"

#include "modules/town_ovl_3fe0d0_p00.h"

/* Change maps using the destination selected by the scene service. */
void forward_selected_entry_to_callback(void) {
    TownResourceContext **root = &town_scene_root;

    (*root)->services->change_map(home_map_change_destinations[(*root)->services->get_player_homerank(0)]);
}
