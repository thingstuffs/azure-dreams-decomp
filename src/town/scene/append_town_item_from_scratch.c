#include "sdk/libc.h"
#include "common.h"
#include "town/scene.h"
#include "town/shop/object.h"
#include "town/scene/map_selection_data.h"

/* Give the player the egg of the town map event. */
void append_town_map_event_egg(void)
{
    DungeonItemEntry item;

    memcpy(&item, &town_map_event_egg, sizeof(item));
    append_town_item(&item);
}
