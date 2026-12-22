#include "town/scene/script_hooks.h"
#include "common.h"
#include "town/scene.h"
#include "shared/game_state.h"

/* f_LandBuildingNo: returns the indexed table byte. */
s32 f_LandBuildingNo(s32 entry_index, s32 unused_1, s32 unused_2, s32 unused_3) {
    return GAME_STATE->building_slots[entry_index][0];
}
