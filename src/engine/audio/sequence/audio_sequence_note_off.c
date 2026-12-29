#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "slus.h"

/* Key off the voices that play this note on this channel; a voice on sustain hold is only marked. */
/* MIDI callers also pass a release velocity; this driver ignores it. */
void audio_sequence_note_off(s32 channel, s32 note, s32 unused_velocity) {
    s32 record_index;
    s32 combined_mask;
    SoundVoiceRecord *record;

    combined_mask = 0;
    for (record_index = 0; record_index < audio_voice_count; record_index++) {
        record = &audio_voice_records[record_index];
        if ((channel & 0xFF) == record->channel && (note & 0xFF) == record->note) {
            if (record->sustain_hold == 0) {
                sound_apply_indexed_voice_envelope(record_index, record);
                combined_mask |= audio_voice_masks[record_index];
                SpuSetKey(SPU_OFF, audio_voice_masks[record_index]);
                record->active = 0;
            } else {
                record->velocity_flags |= 0x80;
            }
        }
    }
    if (combined_mask != 0) {
        SpuSetKey(SPU_OFF, combined_mask);
    }
}

/* Return without performing any work. */
void noop_midi_aftertouch(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2) {
}
