/* Release voices whose envelopes have ended unless cleanup is suspended. */
#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"

/* A nonzero value stops the freeing of finished sound voices. */
void set_sound_flag_update_suppression(short value) {
    audio_voice_drain_suppressed[0] = value;
}

/* Unless suppressed, key off and free sound voices that are keyed on but repeatedly found with a silent envelope. */
void key_off_finished_sound_voices(void) {
    s32 entry_index;
    s32 finished_voice_mask;

    finished_voice_mask = 0;
    if (audio_voice_drain_suppressed[0] == 0) {
        for (entry_index = 0; entry_index < audio_voice_count; entry_index++) {
            if (audio_voice_records[entry_index].slot_state != VOICE_SLOT_FREE) {
                if (SpuGetKeyStatus(audio_voice_masks[entry_index]) == SPU_ON_ENV_OFF) {
                    s32 key_status;
                    u32 counter;

                    counter = audio_voice_records[entry_index].slot_state;
                    if (counter >= VOICE_SLOT_ENV_OFF_SEEN) {
                        finished_voice_mask |= audio_voice_masks[entry_index];
                        do {
                            SpuSetKey(SPU_OFF, audio_voice_masks[entry_index]);
                            key_status = SpuGetKeyStatus(audio_voice_masks[entry_index]);
                        } while (key_status != SPU_OFF_ENV_ON && key_status != SPU_OFF);
                        audio_voice_records[entry_index].slot_state = VOICE_SLOT_FREE;
                    } else {
                        audio_voice_records[entry_index].slot_state = counter + 1;
                    }
                }
            }
        }
    }

    if (finished_voice_mask != 0) {
        SpuSetKey(SPU_OFF, finished_voice_mask);
    }
}

/* Invokes key_off_finished_sound_voices with no arguments. */
void flush_pending_sound_voice_flags(void) {
    key_off_finished_sound_voices();
}
