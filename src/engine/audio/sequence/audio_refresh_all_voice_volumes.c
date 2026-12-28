#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"



/* Recomputes and applies the stereo volume of every voice, up to the voice count, from its channel's controls. */
void audio_refresh_all_voice_volumes(void)
{
    s32 entry_index;

    for (entry_index = 0; entry_index < audio_voice_count; entry_index++) {
        SoundVoiceRecord *entry = &audio_voice_records[entry_index];
        audio_compute_voice_stereo_volumes(entry, &audio_channel_controls[entry->channel]);
        sound_set_indexed_voice_volumes(entry_index, entry->left_volume, entry->right_volume);
    }
}
