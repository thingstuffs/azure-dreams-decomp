#include "shared/town_building_ids.h"
#include "common.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* The building that stands on the player's lot: TOWN_BUILDING_PLAYER_HOME or one of its two larger forms. */
s32 get_finished_player_home_id(void) {
    return town_scene_root->town_state->building_slots[TOWN_LOT_PLAYER_HOME][BUILDING_SLOT_CURRENT];
}
