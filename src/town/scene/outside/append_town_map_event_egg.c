#include "sdk/libc.h"
#include "common.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"
#include "town/scene.h"
#include "town/shop/object.h"
#include "town/scene/map_selection_data.h"

/* Add a Pulunpa egg to the player's town inventory. */
void append_town_map_event_egg(void)
{
    DungeonItemEntry item = { MONSTER_PULUNPA, ITEM_KIND_EGG, 0, 0 };

    append_town_item(&item);
}
