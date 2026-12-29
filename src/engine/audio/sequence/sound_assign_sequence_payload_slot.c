#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"

/* For events 0x11, 0x12, 0x14 and 0x18 (banks 0 to 3): stores the bank payload, then releases its channel and marks
 * it pending. */
void assign_sound_payload_and_release_channel(u16 event)
{
    s32 event_code = event & 0xFF;
    s32 bank_slot;

    sound_assign_bank_payload(event_code);

    switch (event_code) {
    case 0x11:
        bank_slot = 0;
        break;
    case 0x12:
        bank_slot = 1;
        break;
    case 0x14:
        bank_slot = 2;
        break;
    case 0x18:
        bank_slot = 3;
        break;
    default:
        return;
    }

    release_sound_channel_and_mark_pending(bank_slot);
}
