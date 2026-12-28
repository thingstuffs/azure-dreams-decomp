#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"

/* audio_voice_drain_suppressed: short flag array (established in code.c: index 0 set by set_sound_flag_update_suppression). */

/* audio_voice_count: s32 count array (established elsewhere; index 0 = active-entry count). */

/* audio_voice_masks: s32 flag-value array, one entry per audio_voice_records slot. */

/* Store the global halfword value. */
void set_sound_flag_update_suppression(short value) {
    audio_voice_drain_suppressed[0] = value;
}

/* Unless suppressed, key off and free sound voices that are keyed on but repeatedly found with a silent envelope. */
void key_off_finished_sound_voices(void)
{
    s32 entry_index;
    s32 flags;

    flags = 0;
    if (audio_voice_drain_suppressed[0] == 0) {
        for (entry_index = 0; entry_index < audio_voice_count; entry_index++) {
            if (audio_voice_records[entry_index].active != 0) {
                if (SpuGetKeyStatus(audio_voice_masks[entry_index]) == SPU_ON_ENV_OFF) {
                    s32 dispatch_state;
                    u32 counter;

                    counter = audio_voice_records[entry_index].active;
                    if (counter >= 2) {
                        flags |= audio_voice_masks[entry_index];
                        do {
                            SpuSetKey(SPU_OFF, audio_voice_masks[entry_index]);
                            dispatch_state = SpuGetKeyStatus(audio_voice_masks[entry_index]);
                        } while (dispatch_state != SPU_OFF_ENV_ON && dispatch_state != SPU_OFF);
                        audio_voice_records[entry_index].active = 0;
                    } else {
                        audio_voice_records[entry_index].active = counter + 1;
                    }
                }
            }
        }
    }

    if (flags != 0) {
        SpuSetKey(SPU_OFF, flags);
    }
}

/* Invokes key_off_finished_sound_voices with no arguments. */
void flush_pending_sound_voice_flags(void)
{
    key_off_finished_sound_voices();
}
