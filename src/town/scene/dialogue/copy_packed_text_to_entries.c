#include "common.h"
#include "town/scene/dialogue.h"

/* Copies packed text into initialized entries and appends a terminator. */
DialogueTextCell *copy_packed_text_to_entries(DialogueTextCell *entries)
{
    DialogueTextWord packed_text;
    s32 char_index;

    packed_text = dialogue_packed_text_word;
    char_index = 0;
    while (packed_text.characters[char_index] != 0) {
        entries[char_index].character = packed_text.characters[char_index];
        entries[char_index].field1 = 0x19;
        entries[char_index].field3 = 0;
        entries[char_index].field2 = 0;
        char_index++;
    }
    entries[char_index].field1 = 0;
    entries[char_index].character = 0;
    return entries;
}
