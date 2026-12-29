#include "slus/map_state.h"
#include "common.h"
#include "town/player.h"
#include "town/player/state.h"

/* In SCENE_PLACE derive bounds from the rectangles and choose obstacles by map index. Otherwise use the town layout. */
void init_player_motion_bounds(struct TownRectangle **entries) {
    if (map_runtime_state.scene_selector == SCENE_PLACE) {
        init_place_motion_bounds(entries);
        return;
    }
    init_default_town_motion_bounds();
}
