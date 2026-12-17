#include "sdk/libc.h"
#include "common.h"
#include "town/scene.h"
#include "town/shop/object.h"
#include "town/scene/item_scratch_data.h"

/* Pass a four-byte copy of the system scratch data to append_town_item. */
void append_town_item_from_scratch(void)
{
    DungeonItemEntry item;

    memcpy(&item, &town_system_scratch.pending_item, sizeof(item));
    append_town_item(&item);
}
