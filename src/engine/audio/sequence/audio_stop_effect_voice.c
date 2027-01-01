#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"

/* Keys off an active effect voice (channel 16 or above) and waits until the SPU reports it off. Returns 0, or -1 for
 * any other voice. */
s32 audio_stop_effect_voice(s16 slot_id) {
    s32 *busy = &audio_update_guard;
    SoundVoiceRecord *voices = audio_voice_records;
    s32 slot_index = slot_id;
    s32 voice_mask;
    SoundVoiceRecord *voice;
    s32 status;
    u16 active;

    voice = voices + slot_index;
    active = voice->slot_state;
    *busy = AUDIO_UPDATE_BUSY;
    if (!(active == VOICE_SLOT_FREE || voice->channel < AUDIO_CHANNEL_COUNT)) {
        voice_mask = audio_voice_masks[slot_index];
        voice->slot_state = VOICE_SLOT_FREE;
        voice->note = 0;
        sound_apply_indexed_voice_envelope(slot_index, voice);
        sound_reset_indexed_voice_envelope(slot_index);
        SpuSetKey(SPU_OFF, audio_voice_masks[slot_index]);
        do {
            SpuSetKey(SPU_OFF, voice_mask);
            status = SpuGetKeyStatus(voice_mask);
            if (status == SPU_OFF_ENV_ON) {
                break;
            }
        } while (status != SPU_OFF);
    } else {
        audio_update_guard = AUDIO_UPDATE_IDLE;
        return -1;
    }
    audio_update_guard = AUDIO_UPDATE_IDLE;
    return 0;
}
