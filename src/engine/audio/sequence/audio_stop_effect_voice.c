#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"




/* Services an active SPU slot until completion and clears the busy flag. */
s32 audio_stop_effect_voice(s16 slot_id)
{
    s32 *busy = &audio_update_guard.value;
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
        SpuSetKey(0, audio_voice_masks[slot_index]);
        do {
            SpuSetKey(0, slot_handle);
            status = SpuGetKeyStatus(slot_handle);
            if (status == 2) {
                break;
            }
        } while (status != 0);
    } else {
        audio_update_guard.value = 0;
        return -1;
    }
    audio_update_guard.value = 0;
    return 0;
}
