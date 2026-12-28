#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/town_pointees.h"
#include "shared/resident_resources.h"

/* Scale the linked object's value at offset 8 by 64 and add 0x220. */
int scale_scene_position_y(void)
{
    TownPositionState *object_data;
    object_data = town_scene_root->position;
    object_data->y = (object_data->y << 6) + 0x220;
    return object_data->y;
}
