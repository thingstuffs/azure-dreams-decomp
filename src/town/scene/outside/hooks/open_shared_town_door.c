#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "town/scene/hooks.h"
#include "town/data.h"





/* Opens the door whose map change is shared_town_door_map_change_input and keeps it open for 20 steps. */
void open_shared_town_door(void) {
    town_scene_root->services->door_open_demo_set_sub(&shared_town_door_map_change_input, 0x14);
}
