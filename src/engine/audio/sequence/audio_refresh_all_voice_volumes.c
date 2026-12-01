#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"


/* Select the shared audio channel control using the voice channel index. */
extern AudioChannelControl audio_channel_controls[16];


/* Dispatch each active entry with its matching slot, then its field pair with its index. */
void audio_refresh_all_voice_volumes(void)
{
    s32 entry_index;

    for (entry_index = 0; entry_index < audio_voice_count[0]; entry_index++) {
        SoundVoiceRecord *entry = &audio_voice_records[entry_index];
        audio_compute_voice_stereo_volumes(entry, &audio_channel_controls[entry->channel]);
        sound_set_indexed_voice_volumes(entry_index, entry->left_volume, entry->right_volume);
    }
}
