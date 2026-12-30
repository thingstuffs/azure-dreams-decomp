#include "shared/item_ids.h"
#include "shared/dungeon_item_entries.h"
#include "town/scene/dialogue.h"

/* Build meal entries for subtypes 6, 7 and 9 with zero flags and amounts. End the list with zero kind and subtype. */
/* The list of subtypes ends at its zero. */
DungeonItemEntry *build_three_meal_entries(DungeonItemEntry *entries) {
    u8 subtypes[4] = { 6, 7, 9, 0 };
    s32 index;

    index = 0;
    while (subtypes[index] != 0) {
        entries[index].subtype = subtypes[index];
        entries[index].kind = ITEM_KIND_MEAL;
        entries[index].flags = 0;
        entries[index].amount = 0;
        index++;
    }
    entries[index].kind = ITEM_KIND_NONE;
    entries[index].subtype = 0;
    return entries;
}
