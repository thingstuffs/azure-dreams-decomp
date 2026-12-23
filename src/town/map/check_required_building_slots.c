#include "town/map/building_grid_g00638.h"
#include "common.h"
#include "town/map.h"
#include "modules/town_ovl_3fe0d0_p00.h"

#include "shared/object_node.h"
#include "shared/game_state.h"
#include "town/data.h"

/* Checks fixed value pairs and requires all four table values among five indexed pairs. */
s32 check_required_building_slots(void)
{
    TownFiveWords slot_indices = building_pair_indices;
    TownFourWords required_values = required_building_slot_values;
    s32 i;
    s32 j;

    if (GAME_STATE->building_slots[11][0] != 3 && GAME_STATE->building_slots[11][1] != 3) {
        return 0;
    }
    if (GAME_STATE->building_slots[33][0] != 0x29 && GAME_STATE->building_slots[33][1] != 0x29) {
        return 0;
    }
    if (GAME_STATE->building_slots[18][0] != 7 && GAME_STATE->building_slots[18][1] != 7) {
        return 0;
    }
    if (GAME_STATE->building_slots[1][0] != 10 && GAME_STATE->building_slots[1][1] != 10) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 5; j++) {
            if (GAME_STATE->building_slots[slot_indices.value[j]][0] == required_values.value[i] ||
                GAME_STATE->building_slots[slot_indices.value[j]][1] == required_values.value[i]) {
                break;
            }
        }
        if (j == 5) {
            return 0;
        }
    }
    return 1;
}
