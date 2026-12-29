#include "shared/item_ids.h"
#include "shared/dungeon_item_entries.h"
#include "town/scene/restaurant_dialogue_data.h"
#include "town/scene/dialogue.h"

/* Build a terminated list of meals 16-18 with flag 8 set to hide their prices. */
DungeonItemEntry *init_restaurant_meal_entries_16_to_18(DungeonItemEntry *entries)
{
    u8 subtypes[4] = { 16, 17, 18, 0 };
    s32 index;

    index = 0;
    while (subtypes[index] != 0) {
        entries[index].subtype = subtypes[index];
        entries[index].kind = ITEM_KIND_MEAL;
        entries[index].flags = 8;
        entries[index].amount = 0;
        index++;
    }
    entries[index].kind = ITEM_KIND_NONE;
    entries[index].subtype = 0;
    return entries;
}
