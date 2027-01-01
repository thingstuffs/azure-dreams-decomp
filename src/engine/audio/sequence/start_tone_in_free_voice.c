#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus/data.h"

#include "engine/audio/channel_voice.h"

/* Try the first fully off SPU voice, then the first inactive record. Return the started voice index or -1. */
s16 start_tone_in_free_voice(s16 bank, s16 program, s16 tone, s16 note, s16 fine_note,
                             s16 left_gain, s16 right_gain) {
    s32 slot;

    audio_update_guard = AUDIO_UPDATE_BUSY;

    slot = 0;
    while (SpuGetKeyStatus(audio_voice_masks[slot]) != SPU_OFF) {
        slot++;
        if (slot > audio_voice_count - 1) {
            slot = VOICE_SLOT_NONE;
            break;
        }
    }

    if (slot == VOICE_SLOT_NONE) {
        slot = 0;
        while (1) {
            if (audio_voice_records[slot].slot_state == VOICE_SLOT_FREE) {
                break;
            }
            slot++;
            if (slot > audio_voice_count - 1) {
                slot = VOICE_SLOT_NONE;
                break;
            }
        }
    }

    if (slot != VOICE_SLOT_NONE) {
        slot = start_effect_tone_on_voice(slot, bank, program, tone, note, fine_note,
                                          left_gain, right_gain);
    }

    audio_update_guard = AUDIO_UPDATE_IDLE;
    return slot;
}
