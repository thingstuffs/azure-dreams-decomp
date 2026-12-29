#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/town_pointees.h"
#include "shared/resident_resources.h"

/* Scale the linked object's value at offset 8 by 64 and add 0x220. */
int scale_scene_position_y(void)
{
    TownPositionState *position;
    position = town_scene_root->position;
    position->y = (position->y << 6) + 0x220;
    return position->y;
}
