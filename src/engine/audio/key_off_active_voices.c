#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio.h"
#include "slus.h"
/* Combine the masks for all configured voices and pass them to SpuSetKey with selector 0 to key them off. */
void key_off_all_voices(s16 unused) {
    s32 flags;
    s32 flag_index;

    flags = 0;
    for (flag_index = 0; flag_index < audio_voice_count; flag_index++) {
        flags |= audio_voice_masks[flag_index];
    }
    SpuSetKey(SPU_OFF, flags);
}
