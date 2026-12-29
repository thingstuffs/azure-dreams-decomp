#include "town/scene/script_hooks.h"
#include "common.h"
#include "town/scene.h"
#include "shared/game_state.h"

/* Return the building ID in the first byte of the specified land slot. */
s32 f_LandBuildingNo(s32 entry_index) {
    return GAME_STATE->building_slots[entry_index][BUILDING_SLOT_CURRENT];
}
