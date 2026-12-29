#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"



/* Scale the linked record's value by 64 and add 0x220. */
s32 scale_scene_position_x(void) {
    TownPositionState *position;

    position = town_scene_root->position;
    position->x = (position->x << 6) + 0x220;
    return position->x;
}
