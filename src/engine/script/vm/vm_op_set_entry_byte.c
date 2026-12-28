#include "common.h"
#include "engine/script.h"
#include "engine/audio.h"
#include "engine/script/vm.h"

/* Opcode 0x1C: Set byte 2 of the sound-table entry selected by the u8 key. */
void script_set_speaker_resource(MessageWindow *parser)
{
    u8 entry_key;
    SpeakerSoundEntry *entry;

    entry_key = parser->cursor[0];
    parser->cursor++;
    entry = find_speaker_resource_state(entry_key);
    if (entry != 0) {
        entry->current = parser->cursor[0];
    }
    parser->cursor++;
}
