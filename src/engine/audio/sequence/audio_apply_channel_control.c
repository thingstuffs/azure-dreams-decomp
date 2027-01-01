/* MIDI channel controls and their effects on new and sounding notes. */
#include "engine/audio/sequence/channel_and_voice_control.h"
#include "common.h"
#include "slus.h"
#include "engine/entity.h"

/* The notification hook has its own numbering, separate from MIDI controllers. */
enum ChannelNotification {
    CHANNEL_NOTIFY_PAN = 2,
    CHANNEL_NOTIFY_VOLUME = 3,
    CHANNEL_NOTIFY_MODULATION = 4,
    CHANNEL_NOTIFY_EXPRESSION = 5
};

#define MIDI_SWITCH_ON 64

enum {
    FORCE_PITCH_UPDATE = 1,
    NOTE_DELAY_TICKS_PER_UNIT = 2,
    NOTE_VIBRATO_DEPTH_SHIFT = 4,
    TREMOLO_DEPTH_SHIFT = 7
};

static __inline__ void refresh_pitch_if_on_channel(SoundVoiceRecord *voice, u8 channel) {
    if (voice->channel == channel) {
        audio_update_voice_pitch(voice, FORCE_PITCH_UPDATE);
    }
}

/* Recompute pitch without the channel vibrato offset for every matching
 * voice, including records with slot_state equal to VOICE_SLOT_FREE. */
static __inline__ void reset_vibrato_pitch(u8 channel, AudioChannelControl *settings) {
    s32 voice_idx = 0;

    settings->vibrato_offset = 0;
    if (audio_voice_count <= 0) {
        return;
    }
    do {
        refresh_pitch_if_on_channel(&audio_voice_records[voice_idx], channel);
    } while (++voice_idx < audio_voice_count);
}

/* A depth command cancels the previous ramp for this effect. */
static __inline__ void set_note_depth(s32 *target_depth, s32 *depth, u8 *ramp_length,
                                      u8 *configured, s32 new_depth) {
    *target_depth = new_depth;
    *depth = new_depth;
    *ramp_length = 0;
    *configured = 1;
}

/* A zero length or target leaves the old step untouched. Otherwise the minimum step is one. */
static __inline__ void set_note_ramp(u8 *ramp_length, s32 *depth_step,
                                     const s32 *target_depth, u32 length) {
    *ramp_length = length;
    length &= 0xFF;
    if (length != 0 && *target_depth != 0) {
        *depth_step = *target_depth / length;
        if (*depth_step == 0) {
            *depth_step = 1;
        }
    }
}

/* A key can be off while its envelope is still sounding. */
static __inline__ void release_sustained_voice(s32 voice_idx) {
    s32 key_status;

    do {
        SpuSetKey(SPU_OFF, audio_voice_masks[voice_idx]);
        key_status = SpuGetKeyStatus(audio_voice_masks[voice_idx]);
    } while (key_status != SPU_OFF_ENV_ON && key_status != SPU_OFF);
    audio_voice_records[voice_idx].sustain_hold = SEQUENCE_PEDAL_UP;
    audio_voice_records[voice_idx].slot_state = VOICE_SLOT_FREE;
}

/* Apply one MIDI control change. New notes inherit channel settings in
 * start_channel_note. Some controls also affect existing voices or the whole sequence. */
void audio_apply_channel_control(s16 channel_number, s32 control_number, u32 control_value) {
    u8 channel = channel_number;
    u8 control = control_number;
    AudioChannelControl *settings = &audio_channel_controls[channel];
    s32 refresh_volumes = 0;
    s32 stopped_voices = 0;
    s32 voice_idx;
    s32 entry_idx;

    switch (control) {
    /* The mode swaps the roles of modulation and vibrato time.
     * Modulation sets the limit or divisor and also computes the step.
     * A zero input can force a pitch update at both reset tests. */
    case MIDI_CONTROL_MODULATION:
        if (settings->vibrato_mode < MIDI_SWITCH_ON) {
            settings->modulation = control_value & 0xFF;
            settings->vibrato_limit = (u8)control_value * 2;
            if (settings->vibrato_divisor != 0 && settings->vibrato_limit != 0) {
                settings->vibrato_step = (settings->vibrato_limit * 4U) / settings->vibrato_divisor;
            } else {
                reset_vibrato_pitch(channel, settings);
            }
            if ((control_value & 0xFF) == 0 || settings->vibrato_step == 0) {
                reset_vibrato_pitch(channel, settings);
            }
        } else {
            /* Here the quotient is rounded down before doubling. */
            settings->modulation = control_value & 0xFF;
            settings->vibrato_divisor = control_value & 0xFF;
            if ((control_value & 0xFF) != 0 && settings->vibrato_limit != 0) {
                settings->vibrato_step = (settings->vibrato_limit / (control_value & 0xFF)) * 2;
            } else {
                reset_vibrato_pitch(channel, settings);
            }
            if ((control_value & 0xFF) == 0 || settings->vibrato_step == 0) {
                /* BYTES: Same reset. Calling reset_vibrato_pitch here swaps s2 and s3 in sustain. */
                settings->vibrato_offset = 0;
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    refresh_pitch_if_on_channel(&audio_voice_records[voice_idx], channel);
                }
            }
        }
        noop_channel_control_notification(CHANNEL_NOTIFY_MODULATION, channel, settings->modulation);
        break;

    case MIDI_CONTROL_VIBRATO_TIME:
        if (settings->vibrato_mode < MIDI_SWITCH_ON) {
            settings->vibrato_divisor = (u8)control_value;
        } else {
            settings->vibrato_limit = (control_value & 0xFF) * 2;
        }
        break;

    case MIDI_CONTROL_VIBRATO_MODE:
        settings->vibrato_mode = control_value & 0xFF;
        break;

    /* Pitch defaults for the next note on this channel. */
    case MIDI_CONTROL_START_AT_PLAIN_PITCH:
        settings->start_at_plain_pitch = control_value & 0xFF;
        break;

    case MIDI_CONTROL_PORTAMENTO_TIME:
        settings->portamento_time = control_value & 0xFF;
        break;

    /* Share one volume pass across these four controls. Only squaring skips the hook. */
    case MIDI_CONTROL_VOLUME:
        settings->volume = control_value & 0xFF;
        refresh_volumes = 1;
        noop_channel_control_notification(CHANNEL_NOTIFY_VOLUME, channel, settings->volume);
        break;

    case MIDI_CONTROL_PAN:
        settings->pan = (control_value & 0xFF) == 0 ? 1 : (control_value & 0xFF);
        refresh_volumes = 1;
        noop_channel_control_notification(CHANNEL_NOTIFY_PAN, channel, settings->pan);
        break;

    case MIDI_CONTROL_EXPRESSION:
        settings->expression = control_value & 0xFF;
        refresh_volumes = 1;
        noop_channel_control_notification(CHANNEL_NOTIFY_EXPRESSION, channel, settings->expression);
        break;

    case MIDI_CONTROL_VOLUME_SQUARING:
        settings->volume_squaring = control_value & 0xFF;
        refresh_volumes = 1;
        break;

    /* Per-note vibrato changes pitch. Tremolo uses the same ramp rules for volume. */
    case MIDI_CONTROL_NOTE_VIBRATO_DELAY:
        settings->note_vibrato_delay = control_value * NOTE_DELAY_TICKS_PER_UNIT;
        break;

    case MIDI_CONTROL_NOTE_VIBRATO_RATE:
        settings->note_vibrato_rate = control_value;
        break;

    case MIDI_CONTROL_NOTE_VIBRATO_DEPTH:
        set_note_depth(&settings->note_vibrato_target_depth, &settings->note_vibrato_depth,
                       &settings->note_vibrato_ramp_length, &settings->note_vibrato_configured,
                       (control_value & 0xFF) << NOTE_VIBRATO_DEPTH_SHIFT);
        break;

    case MIDI_CONTROL_NOTE_VIBRATO_RAMP:
        set_note_ramp(&settings->note_vibrato_ramp_length, &settings->note_vibrato_depth_step,
                      &settings->note_vibrato_target_depth, control_value);
        break;

    case MIDI_CONTROL_NOTE_TREMOLO_DELAY:
        settings->tremolo_delay = control_value * NOTE_DELAY_TICKS_PER_UNIT;
        break;

    case MIDI_CONTROL_NOTE_TREMOLO_RATE:
        settings->tremolo_rate = control_value;
        break;

    case MIDI_CONTROL_NOTE_TREMOLO_DEPTH:
        set_note_depth(&settings->tremolo_target_depth, &settings->tremolo_depth,
                       &settings->tremolo_ramp_length, &settings->tremolo_configured,
                       (control_value & 0xFF) << TREMOLO_DEPTH_SHIFT);
        break;

    case MIDI_CONTROL_NOTE_TREMOLO_RAMP:
        set_note_ramp(&settings->tremolo_ramp_length, &settings->tremolo_depth_step,
                      &settings->tremolo_target_depth, control_value);
        break;

    /* Master level updates all sequence voices immediately, including inactive ones. */
    case MIDI_CONTROL_MASTER_LEVEL:
        audio_master_level = control_value & 0xFF;
        audio_refresh_sequence_voice_volumes();
        break;

    /* On pedal release, every channel match starts a full scan for
     * note-offs deferred by audio_sequence_note_off. */
    case MIDI_CONTROL_SUSTAIN:
        for (entry_idx = 0; entry_idx < audio_voice_count; entry_idx++) {
            if (channel != audio_voice_records[entry_idx].channel) {
                continue;
            }
            if ((control_value & 0xFF) < MIDI_SWITCH_ON) {
                for (voice_idx = 0; voice_idx < audio_voice_count; voice_idx++) {
                    SoundVoiceRecord *voice = &audio_voice_records[voice_idx];

                    if (voice->channel != channel || !voice->sustain_hold ||
                        !(voice->velocity_flags & VOICE_NOTE_OFF_PENDING)) {
                        continue;
                    }

                    stopped_voices |= audio_voice_masks[voice_idx];
                    release_sustained_voice(voice_idx);
                }
                audio_voice_records[entry_idx].sustain_hold = SEQUENCE_PEDAL_UP;
            } else {
                audio_voice_records[entry_idx].sustain_hold = SEQUENCE_PEDAL_DOWN;
            }
        }

        /* New notes inherit the channel hold. */
        if ((control_value & 0xFF) < MIDI_SWITCH_ON) {
            audio_channel_controls[channel].sustain_hold = SEQUENCE_PEDAL_UP;
        } else {
            audio_channel_controls[channel].sustain_hold = SEQUENCE_PEDAL_DOWN;
        }
        break;

    case MIDI_CONTROL_REVERB:
        settings->reverb = control_value & MIDI_DATA_MASK;
        break;

    /* NRPN low selects the operation and high selects a tone or loop marker.
     * Store DATA in either case. audio_dispatch_midi_event handles the loops. */
    case MIDI_CONTROL_DATA:
        control_value &= 0xFF;
        settings->tone_value = control_value;
        if (settings->nrpn_high != SEQUENCE_LOOP_START &&
            settings->nrpn_high != SEQUENCE_LOOP_END) {
            apply_tone_parameter_command(settings);
        }
        break;

    case MIDI_CONTROL_NRPN_LOW:
        settings->tone_operation = control_value;
        break;

    case MIDI_CONTROL_NRPN_HIGH:
        settings->nrpn_high = control_value;
        break;

    /* All three commands reset tracks and channels across the sequence. */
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

    /* Repeat the pedal's individual key-offs as one SPU request. */
    if (stopped_voices) {
        SpuSetKey(SPU_OFF, stopped_voices);
    }

    /* Update only the active voices on the selected channel. */
    if (refresh_volumes) {
        for (entry_idx = 0; entry_idx < audio_voice_count; entry_idx++) {
            SoundVoiceRecord *voice = &audio_voice_records[entry_idx];

            if (channel == voice->channel && voice->slot_state != VOICE_SLOT_FREE) {
                audio_compute_voice_stereo_volumes(voice, &audio_channel_controls[channel]);
                sound_set_indexed_voice_volumes(entry_idx, voice->left_volume, voice->right_volume);
            }
        }
    }
}

/* Return the word at offset 0xC in the selected table entry. */
int read_audio_channel_control(int unused_0, short entry_index) {
    return audio_channel_controls[entry_index].volume;
}

/* Send controller 7 to the selected channel with the low seven bits of the value. */
void set_audio_channel_volume_control(int unused, short index, int value) {
    audio_apply_channel_control(index, MIDI_CONTROL_VOLUME, value & MIDI_DATA_MASK);
}

/* Returns the indexed audio_channel_controls word at offset 4. */
int audio_get_channel_pan(int unused, short index) {
    return audio_channel_controls[index].pan;
}

/* Send controller 10 to the selected channel with the low seven bits of the value. */
void set_audio_channel_pan_control(int unused, short index, int value) {
    audio_apply_channel_control(index, MIDI_CONTROL_PAN, value & MIDI_DATA_MASK);
}

int audio_get_channel_pitch_bend(int unused, short index) {
    return audio_channel_controls[index].pitch_bend;
}

/* Sets the channel's pitch bend to the low seven bits of value. */
void audio_set_channel_pitch_bend_value(s32 unused, s16 index, s32 value) {
    audio_channel_controls[index].pitch_bend = value & MIDI_DATA_MASK;
}
