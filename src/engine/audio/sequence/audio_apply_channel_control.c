#include "slus/jtbl_80057D20.h"
#include "common.h"
#include "slus.h"
#include "engine/entity.h"

/*
 * Applies channel controls to sequence state, refreshing voice pitch, volume, sustain or tone parameters.
 */
void audio_apply_channel_control(s16 channel_number, s32 control_number, u32 value)
{
    u8 channel = channel_number;
    u8 control = control_number;
    AudioChannelControl *settings = &audio_channel_controls[channel];
    s32 refresh_notes = 0;
    s32 stopped_voices = 0;
    s32 voice_idx;
    u32 control_value;
    s32 entry_idx;
    s32 voice_status;
    s32 pending_voices;
    control_value = value;
    switch (control) {
    case MIDI_CONTROL_MODULATION:
        if ((u32) settings->vibrato_mode < 0x40) {
            settings->modulation = control_value & 0xFF;
            settings->vibrato_limit = (u8) control_value << 1;
            if ((settings->vibrato_divisor != 0) && (settings->vibrato_limit != 0)) {
                settings->vibrato_step = ((u32) settings->vibrato_limit << 2) / settings->vibrato_divisor;
            }
            else {
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    if (audio_voice_records[voice_idx].channel == channel) {
                        audio_update_voice_pitch(&audio_voice_records[voice_idx], 1);
                    }
                }
            }
            if (((control_value & 0xFF) == 0) || (settings->vibrato_step == 0)) {
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    if (audio_voice_records[voice_idx].channel == channel) {
                        audio_update_voice_pitch(&audio_voice_records[voice_idx], 1);
                    }
                }
            }
        }
        else {
            settings->modulation = control_value & 0xFF;
            settings->vibrato_divisor = control_value & 0xFF;
            if (((control_value & 0xFF) != 0) && (settings->vibrato_limit != 0)) {
                settings->vibrato_step = (settings->vibrato_limit / (control_value & 0xFF)) << 1;
            }
            else {
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    if (audio_voice_records[voice_idx].channel == channel) {
                        audio_update_voice_pitch(&audio_voice_records[voice_idx], 1);
                    }
                }
            }
            if (((control_value & 0xFF) == 0) || (settings->vibrato_step == 0)) {
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    if (audio_voice_records[voice_idx].channel == channel) {
                        audio_update_voice_pitch(&audio_voice_records[voice_idx], 1);
                    }
                }
            }
        }
        noop_channel_control_notification(4, channel, settings->modulation);
        break;

    case MIDI_CONTROL_VIBRATO_TIME:
        if ((u32) settings->vibrato_mode < 0x40) {
            settings->vibrato_divisor = (u8) control_value;
        }
        else {
            settings->vibrato_limit = (control_value & 0xFF) << 1;
        }
        break;

    case MIDI_CONTROL_VIBRATO_MODE:
        settings->vibrato_mode = control_value & 0xFF;
        break;

    case MIDI_CONTROL_START_AT_PLAIN_PITCH:
        settings->start_at_plain_pitch = control_value & 0xFF;
        break;

    case MIDI_CONTROL_PORTAMENTO_TIME:
        settings->portamento_time = control_value & 0xFF;
        break;

    case MIDI_CONTROL_VOLUME:
        {
            settings->volume = control_value & 0xFF;
            pending_voices = 1;
            refresh_notes = pending_voices;
            noop_channel_control_notification(3, channel, control_value & 0xFF);
            break;
        }

    case MIDI_CONTROL_PAN:
        {
            settings->pan = ((control_value & 0xFF) == 0) ? (1) : (control_value & 0xFF);
            pending_voices = 1;
            refresh_notes = pending_voices;
            noop_channel_control_notification(2, channel, settings->pan);
            break;
        }

    case MIDI_CONTROL_EXPRESSION:
        {
            settings->expression = control_value & 0xFF;
            pending_voices = 1;
            refresh_notes = pending_voices;
            noop_channel_control_notification(5, channel, control_value & 0xFF);
            break;
        }

    case MIDI_CONTROL_VOLUME_SQUARING:
        {
            settings->volume_squaring = control_value & 0xFF;
            pending_voices = 1;
            refresh_notes = pending_voices;
            break;
        }

    case MIDI_CONTROL_NOTE_VIBRATO_DELAY:
        settings->note_vibrato_delay = control_value << 1;
        break;

    case MIDI_CONTROL_NOTE_VIBRATO_RATE:
        settings->note_vibrato_rate = control_value;
        break;

    case MIDI_CONTROL_NOTE_VIBRATO_DEPTH:
        settings->note_vibrato_target_depth = (control_value & 0xFF) << 4;
        settings->note_vibrato_depth = (control_value & 0xFF) << 4;
        settings->note_vibrato_ramp_length = 0;
        settings->note_vibrato_configured = 1;
        break;

    case MIDI_CONTROL_NOTE_VIBRATO_RAMP:
        settings->note_vibrato_ramp_length = control_value;
        if (((control_value & 0xFF) != 0) && (settings->note_vibrato_target_depth != 0)) {
            settings->note_vibrato_depth_step = settings->note_vibrato_target_depth / (control_value & 0xFF);
            if (settings->note_vibrato_depth_step == 0) {
                settings->note_vibrato_depth_step = 1;
            }
        }
        break;

    case MIDI_CONTROL_NOTE_TREMOLO_DELAY:
        settings->tremolo_delay = control_value << 1;
        break;

    case MIDI_CONTROL_NOTE_TREMOLO_RATE:
        settings->tremolo_rate = control_value;
        break;

    case MIDI_CONTROL_NOTE_TREMOLO_DEPTH:
        settings->tremolo_target_depth = (control_value & 0xFF) << 7;
        settings->tremolo_depth = (control_value & 0xFF) << 7;
        settings->tremolo_ramp_length = 0;
        settings->tremolo_configured = 1;
        break;

    case MIDI_CONTROL_NOTE_TREMOLO_RAMP:
        settings->tremolo_ramp_length = control_value;
        if (((control_value & 0xFF) != 0) && (settings->tremolo_target_depth != 0)) {
            settings->tremolo_depth_step = settings->tremolo_target_depth / (control_value & 0xFF);
            if (settings->tremolo_depth_step == 0) {
                settings->tremolo_depth_step = 1;
            }
        }
        break;

    case MIDI_CONTROL_MASTER_LEVEL:
        audio_master_level = control_value & 0xFF;
        audio_refresh_sequence_voice_volumes();
        break;

    case MIDI_CONTROL_SUSTAIN:
        for (entry_idx = 0; entry_idx < audio_voice_count; entry_idx++) {
            if (channel == audio_voice_records[entry_idx].channel) {
                if ((control_value & 0xFF) < 0x40) {
                    for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                        if (((audio_voice_records[voice_idx].channel == channel) && (audio_voice_records[voice_idx].sustain_hold != 0))
                            && (audio_voice_records[voice_idx].velocity_flags & 0x80)) {
                            voice_status = audio_voice_masks[voice_idx];
                            pending_voices = stopped_voices;
                            pending_voices |= voice_status;
                            stopped_voices = pending_voices;
                            do {
                                SpuSetKey(SPU_OFF, audio_voice_masks[voice_idx]);
                                voice_status = SpuGetKeyStatus(audio_voice_masks[voice_idx]);
                            }
                            while ((voice_status != SPU_OFF_ENV_ON) && (voice_status != SPU_OFF));
                            audio_voice_records[voice_idx].sustain_hold = 0;
                            audio_voice_records[voice_idx].active = 0;
                        }
                    }

                    audio_voice_records[entry_idx].sustain_hold = 0;
                }
                else {
                    audio_voice_records[entry_idx].sustain_hold = 1;
                }
            }
        }

        if ((control_value & 0xFF) < 0x40) {
            audio_channel_controls[channel].sustain_hold = 0;
        }
        else {
            audio_channel_controls[channel].sustain_hold = 1;
        }
        break;

    case MIDI_CONTROL_REVERB:
        settings->reverb = control_value & 0x7F;
        break;

    case MIDI_CONTROL_DATA:
        settings->tone_value = control_value;
        if ((settings->nrpn_high != SEQUENCE_LOOP_START) && (settings->nrpn_high != SEQUENCE_LOOP_END)) {
            apply_tone_parameter_command(settings);
        }
        break;

    case MIDI_CONTROL_NRPN_LOW:
        settings->tone_operation = control_value;
        break;

    case MIDI_CONTROL_NRPN_HIGH:
        settings->nrpn_high = control_value;
        break;

    case MIDI_CONTROL_ALL_SOUND_OFF:

    case MIDI_CONTROL_RESET:

    case MIDI_CONTROL_ALL_NOTES_OFF:
        audio_reset_sequence_tracks_and_channels();
        break;

    case MIDI_CONTROL_MONO:
        settings->mono = control_value;
        break;

    default:
        break;
    }

    if (stopped_voices) {
        SpuSetKey(SPU_OFF, stopped_voices);
    }
    if (refresh_notes) {
        for (entry_idx = 0; entry_idx < audio_voice_count; entry_idx++) {
            if ((channel == audio_voice_records[entry_idx].channel) && (audio_voice_records[entry_idx].active != 0)) {
                audio_compute_voice_stereo_volumes(&audio_voice_records[entry_idx], &audio_channel_controls[channel]);
                sound_set_indexed_voice_volumes(entry_idx, audio_voice_records[entry_idx].left_volume, audio_voice_records[entry_idx].right_volume);
            }
        }
    }
}

/* Return the word at offset 0xC in the selected table entry. */
int read_audio_channel_control(int unused_0, short entry_index)
{
    return audio_channel_controls[entry_index].volume;
}

/* Send command seven for the indexed entity with a seven-bit value. */
void set_audio_channel_volume_control(int unused, short index, int value)
{
    audio_apply_channel_control(index, 7, value & 0x7F);
}

/* Returns the indexed audio_channel_controls word at offset 4. */
int audio_get_channel_pan(int unused, short index)
{
    return audio_channel_controls[index].pan;
}

/* Send command ten for the indexed entity with a seven-bit value. */
void set_audio_channel_pan_control(int unused, short index, int value)
{
    audio_apply_channel_control(index, 10, value & 0x7F);
}

int audio_get_channel_pitch_bend(int unused, short index) {
    return audio_channel_controls[index].pitch_bend;
}

/* Sets the channel's pitch bend to the low seven bits of value. */
void audio_set_channel_pitch_bend_value(s32 unused, s16 index, s32 value) {
    audio_channel_controls[index].pitch_bend = value & 0x7F;
}
