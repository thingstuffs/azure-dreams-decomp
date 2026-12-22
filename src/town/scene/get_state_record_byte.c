#include "common.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

s32 get_state_record_byte(void) {
    return town_scene_root->town_state->building_slots[11][0];
}
