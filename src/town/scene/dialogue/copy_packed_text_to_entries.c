#include "shared/dungeon_item_entries.h"
#include "town/scene/dialogue.h"

/* Copies packed text into initialized entries and appends a terminator. */
/* The shop treats each nonzero byte as a subtype and stops at the first free item slot. */
DungeonItemEntry *copy_packed_text_to_entries(DungeonItemEntry *entries)
{
    DialogueTextWord subtypes;
    s32 index;

    subtypes = dialogue_packed_text_word;
    index = 0;
    while (subtypes.characters[index] != 0) {
        entries[index].subtype = subtypes.characters[index];
        entries[index].kind = 0x19;
        entries[index].flags = 0;
        entries[index].amount = 0;
        index++;
    }
    entries[index].kind = 0;
    entries[index].subtype = 0;
    return entries;
}
