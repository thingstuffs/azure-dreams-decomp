#include "common.h"
#include "slus/map_state.h"
#include "town/shop.h"

/* Tests for maps 37 through 41 in SCENE_PLACE. */
s32 is_in_monster_hut_map(void) {
    MapRuntimeState *global_state = &map_runtime_state;

    if (global_state->scene_selector == SCENE_PLACE) {
        if (global_state->map_index >= 37 && global_state->map_index <= 41) {
            return 1;
        }
    }
    return 0;
}
