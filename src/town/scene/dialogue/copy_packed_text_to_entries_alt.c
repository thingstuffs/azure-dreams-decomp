#include "common.h"
#include "town/scene/restaurant_dialogue_data.h"
#include "town/scene/dialogue.h"

/* Copy the packed text into initialized entries and append a terminator. */
DialogueTextCell *copy_packed_text_to_entries_alt(DialogueTextCell *entries)
{
    DialogueTextWord packed_text;
    s32 char_index;

    packed_text = restaurant_packed_dialogue_text;
    char_index = 0;
    while (packed_text.characters[char_index] != 0) {
        entries[char_index].character = packed_text.characters[char_index];
        entries[char_index].field1 = 0x19;
        entries[char_index].field3 = 8;
        entries[char_index].field2 = 0;
        char_index++;
    }
    entries[char_index].field1 = 0;
    entries[char_index].character = 0;
    return entries;
}
