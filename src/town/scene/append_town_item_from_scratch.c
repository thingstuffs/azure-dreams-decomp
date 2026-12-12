#include "sdk/libc.h"
#include "common.h"
#include "town/scene.h"
#include "town/shop/object.h"

typedef struct {
    u8 pad00[0x20];
    s8 copy_source[12];
    u8 pad2C[0x34];
} TownSystemScratch;

extern TownSystemScratch town_system_scratch;

/* Pass a four-byte copy of the system scratch data to append_town_item. */
void append_town_item_from_scratch(void)
{
    DungeonItemEntry item;

    memcpy(&item, town_system_scratch.copy_source, sizeof(item));
    append_town_item(&item);
}
