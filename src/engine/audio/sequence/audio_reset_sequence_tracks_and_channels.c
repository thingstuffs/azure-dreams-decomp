#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/audio_master_level.h"
#include "engine/audio/sequence/channel_and_voice_control.h"

/* Resets the sequence tracks, the sequence channels and their voices, keying the voices off, and sets the master
 * level. */
void audio_reset_sequence_tracks_and_channels(void) {
    s32 sequence_voice_mask;
    s32 entry_index;
    s32 voice_mask;

    sequence_voice_mask = 0;
    audio_master_level = AUDIO_LEVEL_MAX;
    for (entry_index = 0; entry_index < SEQUENCE_TRACK_COUNT; entry_index++) {
        audio_sequence_tracks[entry_index].position = 0;
        audio_sequence_tracks[entry_index].loop_position = 0;
        audio_sequence_tracks[entry_index].loop_count = 0;
        audio_sequence_tracks[entry_index].unk_0C = 0;
        audio_sequence_tracks[entry_index].delay_ticks = 0;
        audio_sequence_tracks[entry_index].length = 0;
        audio_sequence_tracks[entry_index].end_position = 0;
        audio_sequence_tracks[entry_index].tempo = 0;
        audio_sequence_tracks[entry_index].tick_step = 0;
        audio_sequence_tracks[entry_index].unk_28 = 0;
        audio_sequence_tracks[entry_index].track_finished = TRACK_FINISHED;
        audio_sequence_tracks[entry_index].time_signature = 0;
        audio_sequence_tracks[entry_index].track_start_position = 0;
        audio_sequence_tracks[entry_index].tick_accumulator = 120;
        audio_sequence_tracks[entry_index].delay_remainder = 0;
        audio_sequence_tracks[entry_index].unk_48 = 0;
        audio_sequence_tracks[entry_index].using_running_status = RUNNING_STATUS_UNINITIALIZED;
        audio_sequence_tracks[entry_index].running_status = 0;
        audio_sequence_tracks[entry_index].channel = 0;
    }

    for (entry_index = 0; entry_index < audio_voice_count; entry_index++) {
        if (audio_voice_records[entry_index].channel < AUDIO_CHANNEL_COUNT) {
            audio_voice_records[entry_index].index = entry_index;
            audio_voice_records[entry_index].slot_state = VOICE_SLOT_FREE;
            audio_voice_records[entry_index].pan = AUDIO_PAN_CENTER;
            audio_voice_records[entry_index].sustain_hold = SEQUENCE_PEDAL_UP;
            audio_voice_records[entry_index].vibrato_phase = 0;
            audio_voice_records[entry_index].vibrato_delay_ticks = 0;
            audio_voice_records[entry_index].vibrato_ramp_ticks = 0;
            audio_voice_records[entry_index].vibrato_depth = 0;
            audio_voice_records[entry_index].vibrato_target_depth = 0;
            audio_voice_records[entry_index].vibrato_offset = 0;
            audio_voice_records[entry_index].tremolo_phase = 0;
            audio_voice_records[entry_index].tremolo_delay_ticks = 0;
            audio_voice_records[entry_index].tremolo_ramp_ticks = 0;
            audio_voice_records[entry_index].tremolo_depth = 0;
            audio_voice_records[entry_index].tremolo_target_depth = 0;
            audio_voice_records[entry_index].tremolo_offset = 0;
            audio_voice_records[entry_index].last_pitch_bend = PITCH_BEND_CENTER;
            audio_voice_records[entry_index].pitch_bend = PITCH_BEND_CENTER;
            voice_mask = audio_voice_masks[entry_index];
            sound_reset_indexed_voice_envelope(entry_index);
            sequence_voice_mask |= voice_mask;
            SpuSetKey(SPU_OFF, voice_mask);
        }
    }

    for (entry_index = 0; entry_index < AUDIO_CHANNEL_COUNT; entry_index++) {
        audio_channel_controls[entry_index].volume = AUDIO_LEVEL_MAX;
        audio_channel_controls[entry_index].pan = AUDIO_PAN_CENTER;
        audio_channel_controls[entry_index].sustain_hold = SEQUENCE_PEDAL_UP;
        audio_channel_controls[entry_index].pitch_bend = PITCH_BEND_CENTER;
        audio_channel_controls[entry_index].expression = AUDIO_LEVEL_MAX;
        audio_channel_controls[entry_index].f20 = 0x7F;
        audio_channel_controls[entry_index].f24 = 0x7F;
        audio_channel_controls[entry_index].modulation = 0;
        audio_channel_controls[entry_index].vibrato_offset = 0;
        audio_channel_controls[entry_index].vibrato_divisor = 0;
        audio_channel_controls[entry_index].vibrato_limit = 0;
        audio_channel_controls[entry_index].vibrato_mode = 0;
        audio_channel_controls[entry_index].f94 = 0;
        audio_channel_controls[entry_index].reverb = CHANNEL_REVERB_USE_TONE;
        audio_channel_controls[entry_index].note_vibrato_phase = 0;
        audio_channel_controls[entry_index].note_vibrato_delay_ticks = 0;
        audio_channel_controls[entry_index].note_vibrato_ramp_ticks = 0;
        audio_channel_controls[entry_index].note_vibrato_depth = 0;
        audio_channel_controls[entry_index].note_vibrato_target_depth = 0;
        audio_channel_controls[entry_index].tremolo_phase = 0;
        audio_channel_controls[entry_index].tremolo_delay_ticks = 0;
        audio_channel_controls[entry_index].tremolo_ramp_ticks = 0;
        audio_channel_controls[entry_index].tremolo_depth = 0;
        audio_channel_controls[entry_index].tremolo_target_depth = 0;
        audio_channel_controls[entry_index].start_at_plain_pitch = 0;
        audio_channel_controls[entry_index].volume_squaring = 0;
        audio_channel_controls[entry_index].portamento_time = 0;
        audio_channel_controls[entry_index].mono = 0;
    }

    SpuSetKey(SPU_OFF, sequence_voice_mask);
}
