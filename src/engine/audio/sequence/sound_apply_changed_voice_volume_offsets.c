#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"





/* Sets the volumes of each voice whose tremolo offset has changed, adding the offset to left and right. */
void sound_apply_changed_voice_volume_offsets(void) {
    s32 entry_index;
    SoundVoiceRecord *entry;
    s32 offset;
    u32 reference_offset;

    for (entry_index = 0; entry_index < audio_voice_count; entry_index++) {
        entry = &audio_voice_records[entry_index];
        reference_offset = entry->applied_tremolo_offset;
        offset = entry->tremolo_offset;
        if (reference_offset != offset) {
            sound_set_indexed_voice_volumes(entry_index, entry->left_volume + offset, entry->right_volume + offset);
        }
    }
}
