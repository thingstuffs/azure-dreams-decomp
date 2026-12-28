#include "slus/map_state.h"
#include "common.h"
#include "town/player.h"
#include "town/player/state.h"

/* Dispatch to the parameterized handler in SCENE_PLACE or the default handler otherwise. */
void init_player_motion_bounds(struct TownRectangle **entries) {
    if (map_runtime_state.scene_selector == SCENE_PLACE) {
        init_place_motion_bounds(entries);
        return;
    }
    init_default_town_motion_bounds();
}
