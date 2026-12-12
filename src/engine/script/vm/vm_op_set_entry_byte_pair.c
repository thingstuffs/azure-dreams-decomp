#include "common.h"
#include "engine/script.h"
#include "engine/audio.h"
#include "engine/script/vm.h"

/* Opcode 0x53: Set bytes 2 and 3 of the sound-table entry selected by the u8 key. */
void script_set_sound_entry_bytes(MessageWindow *parser)
{
    u8 entry_key;
    u8 entry_value;
    SpeakerSoundEntry *entry;

    entry_key = parser->cursor[0];
    parser->cursor = parser->cursor + 1;
    entry = find_sound_table_entry(entry_key);
    if (entry != 0) {
        entry_value = parser->cursor[0];
        entry->current = entry_value;
        entry->fallback = entry_value;
    }
    parser->cursor = parser->cursor + 1;
}
