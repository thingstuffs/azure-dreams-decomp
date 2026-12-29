#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus/data.h"

#include "engine/audio/channel_voice.h"

/* Starts the voice on the first channel whose key is off, or else on the first inactive one; returns -1 if there is
 * none. */
s16 start_tone_in_free_voice(s16 bank, s16 program, s16 tone, s16 note, s16 fine_note,
    s16 left_gain, s16 right_gain)
{
    s32 slot;

    audio_update_guard = 1;

    slot = 0;
    while (SpuGetKeyStatus(audio_voice_masks[slot]) != SPU_OFF) {
        slot++;
        if (slot > audio_voice_count - 1) {
            slot = -1;
            break;
        }
    }

    if (slot == -1) {
        slot = 0;
        while (1) {
            if (audio_voice_records[slot].active == 0) {
                break;
            }
            slot++;
            if (slot > audio_voice_count - 1) {
                slot = -1;
                break;
            }
        }
    }

    if (slot != -1) {
        slot = start_voice_on_channel(slot, bank, program, tone, note, fine_note,
            left_gain, right_gain);
    }

    audio_update_guard = 0;
    return slot;
}
