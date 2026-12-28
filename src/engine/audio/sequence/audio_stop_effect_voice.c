#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"




/* Keys off an active effect voice (channel 16 or above) and waits until the SPU reports it off. Returns 0, or -1 for
 * any other voice. */
s32 audio_stop_effect_voice(s16 slot_id)
{
    s32 *busy = &audio_update_guard;
    SoundVoiceRecord *voices = audio_voice_records;
    s32 slot_index = slot_id;
    s32 slot_handle;
    SoundVoiceRecord *voice;
    s32 status;
    u16 active;

    voice = voices + slot_index;
    active = voice->active;
    *busy = 1;
    if (!(active == 0 || voice->channel < 0x10)) {
        slot_handle = audio_voice_masks[slot_index];
        voice->active = 0;
        voice->note = 0;
        sound_apply_indexed_voice_envelope(slot_index, voice);
        sound_reset_indexed_voice_envelope(slot_index);
        SpuSetKey(SPU_OFF, audio_voice_masks[slot_index]);
        do {
            SpuSetKey(SPU_OFF, slot_handle);
            status = SpuGetKeyStatus(slot_handle);
            if (status == SPU_OFF_ENV_ON) {
                break;
            }
        } while (status != SPU_OFF);
    } else {
        audio_update_guard = 0;
        return -1;
    }
    audio_update_guard = 0;
    return 0;
}
