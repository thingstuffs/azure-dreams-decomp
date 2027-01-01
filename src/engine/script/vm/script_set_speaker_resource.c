#include "common.h"
#include "engine/script.h"
#include "engine/audio.h"
#include "engine/script/vm.h"

/* Opcode 0x1C: Set the given speaker's current display resource. */
void script_set_speaker_resource(MessageWindow *parser) {
    u8 entry_key;
    SpeakerSoundEntry *speaker_resource_state;

    entry_key = parser->cursor[0];
    parser->cursor++;
    speaker_resource_state = find_speaker_resource_state(entry_key);
    if (speaker_resource_state != NULL) {
        speaker_resource_state->current = parser->cursor[0];
    }
    parser->cursor++;
}
