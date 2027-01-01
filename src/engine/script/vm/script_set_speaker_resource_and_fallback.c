#include "common.h"
#include "engine/script.h"
#include "engine/audio.h"
#include "engine/script/vm.h"

/* Opcode 0x53: Set both the current and the fallback display resource of the given speaker. */
void script_set_speaker_resource_and_fallback(MessageWindow *parser) {
    u8 entry_key;
    u8 entry_value;
    SpeakerSoundEntry *speaker_resource_state;

    entry_key = parser->cursor[0];
    parser->cursor++;
    speaker_resource_state = find_speaker_resource_state(entry_key);
    if (speaker_resource_state != NULL) {
        entry_value = parser->cursor[0];
        speaker_resource_state->current = entry_value;
        speaker_resource_state->fallback = entry_value;
    }
    parser->cursor++;
}
