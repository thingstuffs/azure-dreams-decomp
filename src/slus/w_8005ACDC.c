#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"

/* D_80073828: short flag array (established in code.c: index 0 set by func_8005ACD0). */

/* D_80073734: s32 count array (established elsewhere; index 0 = active-entry count). */

/* D_80073740: s32 flag-value array, one entry per D_80085458 slot. */

/* Advance active entry counters, drain ready flags, and apply the combined flags unless suppressed. */
void drain_ready_sound_voice_flags(void)
{
    s32 entry_index;
    s32 flags;

    flags = 0;
    if (audio_voice_drain_suppressed[0] == 0) {
        for (entry_index = 0; entry_index < audio_voice_count[0]; entry_index++) {
            if (audio_voice_records[entry_index].active != 0) {
                if (SpuGetKeyStatus(audio_voice_masks[entry_index]) == 3) {
                    s32 dispatch_state;
                    u32 counter;

                    counter = audio_voice_records[entry_index].active;
                    if (counter >= 2) {
                        flags |= audio_voice_masks[entry_index];
                        do {
                            SpuSetKey(0, audio_voice_masks[entry_index]);
                            dispatch_state = SpuGetKeyStatus(audio_voice_masks[entry_index]);
                        } while (dispatch_state != 2 && dispatch_state != 0);
                        audio_voice_records[entry_index].active = 0;
                    } else {
                        audio_voice_records[entry_index].active = counter + 1;
                    }
                }
            }
        }
    }

    if (flags != 0) {
        SpuSetKey(0, flags);
    }
}
