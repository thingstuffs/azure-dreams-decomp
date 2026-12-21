#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"



/* Scale the linked record's value by 64 and add 0x220. */
s32 scale_scene_position_x(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    TownPositionState *record;

    record = town_scene_root->position;
    record->x = (s32) ((record->x << 6) + 0x220);
    return record->x;
}
