#include "common.h"
#include "town/scene.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Chooses one of two buildings at random, 21 or 19; the game has no name for either. init_town_map_sets_building_and_doors
 * asks for a new choice while the flag Ftt_pad01 is clear. */
s32 choose_event_building(void) {
    s32 *chosen_building;
    s32 building_number;

    chosen_building = &town_scene_root->town_state->town_progress[0].progress.value;
    if (town_scene_root->services->rand_sn(2) & 1) {
        building_number = 0x15;
    } else {
        building_number = 0x13;
    }
    *chosen_building = building_number;
    return 1;
}
