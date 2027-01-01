#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "shared/audio_commands.h"
#include "engine/audio/data.h"

/* For events 0x11, 0x12, 0x14 and 0x18 (banks 0 to 3): stores the bank payload, then releases the bank slot and marks
 * it pending. */
void assign_sound_payload_and_release_channel(u16 event) {
    s32 event_code = event & 0xFF;
    s32 bank_slot;

    sound_assign_bank_payload(event_code);

    switch (event_code) {
    case AUDIO_LOAD_BANK_0:
        bank_slot = AUDIO_BANK_SEQUENCE;
        break;
    case AUDIO_LOAD_BANK_1:
        bank_slot = AUDIO_BANK_COMMON;
        break;
    case AUDIO_LOAD_BANK_2:
        bank_slot = AUDIO_BANK_SCENE;
        break;
    case AUDIO_LOAD_BANK_3:
        bank_slot = AUDIO_BANK_SPECIAL;
        break;
    default:
        return;
    }

    release_sound_channel_and_mark_pending(bank_slot);
}
