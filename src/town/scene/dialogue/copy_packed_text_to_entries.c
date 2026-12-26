#include "shared/item_ids.h"
#include "shared/dungeon_item_entries.h"
#include "town/scene/dialogue.h"

/* Copies packed text into initialized entries and appends a terminator. */
/* The shop treats each nonzero byte as a subtype and stops at the first free item slot. */
DungeonItemEntry *copy_packed_text_to_entries(DungeonItemEntry *entries)
{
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
    entries[index].kind = 0;
    entries[index].subtype = 0;
    return entries;
}
