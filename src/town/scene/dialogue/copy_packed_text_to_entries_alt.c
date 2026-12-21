#include "shared/dungeon_item_entries.h"
#include "town/scene/restaurant_dialogue_data.h"
#include "town/scene/dialogue.h"

/* Build the restaurant shop list with the flag set on each occupied entry. */
DungeonItemEntry *copy_packed_text_to_entries_alt(DungeonItemEntry *entries)
{
    DialogueTextWord subtypes;
    s32 index;

    subtypes = restaurant_packed_dialogue_text;
    index = 0;
    while (subtypes.characters[index] != 0) {
        entries[index].subtype = subtypes.characters[index];
        entries[index].kind = 0x19;
        entries[index].flags = 8;
        entries[index].amount = 0;
        index++;
    }
    entries[index].kind = 0;
    entries[index].subtype = 0;
    return entries;
}
