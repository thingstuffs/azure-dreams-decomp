#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"


/* Passes town_overlay_map_change_input to the town map-change service. */
void change_map_to_dungeon(void) {
    town_scene_root->services->change_map(&town_overlay_map_change_input);
}
