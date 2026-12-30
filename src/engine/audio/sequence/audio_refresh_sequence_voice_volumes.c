#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"

/* Recomputes and applies the stereo volume of every voice on a channel below 16, the sequence channels. */
void audio_refresh_sequence_voice_volumes(void) {
    s32 entry_index;

    for (entry_index = 0; entry_index < audio_voice_count; entry_index++) {
        if (audio_voice_records[entry_index].channel < AUDIO_CHANNEL_COUNT) {
            audio_compute_voice_stereo_volumes(&audio_voice_records[entry_index],
                                               &audio_channel_controls[audio_voice_records[entry_index].channel]);
            sound_set_indexed_voice_volumes(entry_index, audio_voice_records[entry_index].left_volume,
                                            audio_voice_records[entry_index].right_volume);
        }
    }
}
