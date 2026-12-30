#include "common.h"
#include "engine/script.h"
#include "engine/audio.h"
#include "engine/script/vm.h"

/* Opcode 0x53: Set both the current and the fallback display resource of the given speaker. */
void script_set_speaker_resource_and_fallback(MessageWindow *parser) {
    u8 entry_key;
    u8 entry_value;
    SpeakerSoundEntry *entry;

    entry_key = parser->cursor[0];
    parser->cursor++;
    entry = find_speaker_resource_state(entry_key);
    if (entry != NULL) {
        entry_value = parser->cursor[0];
        entry->current = entry_value;
        entry->fallback = entry_value;
    }
    parser->cursor++;
}
