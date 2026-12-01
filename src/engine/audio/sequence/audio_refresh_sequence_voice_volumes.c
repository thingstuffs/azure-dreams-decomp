#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"


/* Pass the selected shared audio channel control to the voice volume updater. */
extern AudioChannelControl audio_channel_controls[16];


/* Process each entry with a valid dispatch index using its dispatch record and parameters. */
void audio_refresh_sequence_voice_volumes(void) {
    s32 entry_index;

    for (entry_index = 0; entry_index < audio_voice_count[0]; entry_index++) {
        if ((u16)audio_voice_records[entry_index].channel < 0x10) {
            audio_compute_voice_stereo_volumes(&audio_voice_records[entry_index], &audio_channel_controls[audio_voice_records[entry_index].channel]);
            sound_set_indexed_voice_volumes(entry_index, audio_voice_records[entry_index].left_volume, audio_voice_records[entry_index].right_volume);
        }
    }
}
