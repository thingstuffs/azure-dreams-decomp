#include "shared/record_ptrs.h"
#include "shared/game_work.h"

#include "shared/town_pointees.h"

/* Scale the linked object's value at offset 8 by 64 and add 0x220. */
void scale_scene_position_y(void)
{
    TownPositionState *object_data;
    object_data = *(TownPositionState **)((unsigned char *)town_scene_root + 0x1C);
    object_data->y = (object_data->y << 6) + 0x220;
}
