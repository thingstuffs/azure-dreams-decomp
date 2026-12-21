#include "shared/record_ptrs.h"
#include "shared/game_work.h"

#include "shared/town_pointees.h"

/* Scale the linked object's value at offset 8 by 64 and add 0x220. */
int scale_scene_position_y(int unused_0, int unused_1, int unused_2, int unused_3)
{
    TownPositionState *object_data;
    object_data = *(TownPositionState **)((unsigned char *)town_scene_root + 0x1C);
    object_data->y = (object_data->y << 6) + 0x220;
    return object_data->y;
}
