#include "common.h"
#include "sdk/libsnd.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus/data.h"
#include "slus.h"
#include "sdk/libspu.h"
#include "engine/audio/bank_table.h"

extern s32 D_80073734_late[4] __asm__("D_80073734");  /* D_80073734_late is a second declaration of D_80073734, made because the voice loops do not match without it. */

/* Allocates or reuses voices for matching tones and applies channel note settings. */
void start_channel_note(u8 channel_id, s16 note, u8 velocity) {
    u8 tone_pan;
    u8 vibrato_configured;
    s32 stack_pad[6];
    u16 tone_idx;
    s32 tone_group_index;
    u16 program_id;
    SoundBankData *bank_data;
    SoundBankData *bank_header;
    ProgAtr *program;
    s32 reuse_active_mono;
    u32 note_key;
    u16 channel_key;
    AudioChannelControl *channel;
    VagAtr *tone;
    SoundVoiceRecord *voice;
    u16 *sample_sizes;
    u8 *bank_bytes;
    s16 start_note;
    s16 voice_idx;
    s32 entry_idx;
    s32 sample_offset;
    s16 sample_id;
    s32 voice_status;
    u32 prev_note;
    u8 glide_note;
    s32 match_note;
    u32 match_channel;
    u16 adsr1;
    u16 adsr2;

    tone_group_index = 0;
    entry_idx = 0;
    channel = &audio_channel_controls[channel_id];
    bank_header = audio_bank_slots[audio_current_bank_slot].source;
    program_id = channel->program;
    bank_data = bank_header;
    for (entry_idx = 0; entry_idx < program_id; entry_idx++) {
        if (bank_data->programs[entry_idx].tones != 0) {
            tone_group_index++;
        }
    }
    program = &bank_data->programs[program_id];
    start_note = (u8)note;
    tone_idx = 0;
    if (program->tones == 0) {
        return;
    }
    note_key = note & 0xFF;
    channel_key = channel_id;
    do {
        tone = &bank_data->tones[tone_group_index * VAB_TONES_PER_PROGRAM + tone_idx];
        reuse_active_mono = 0;
        if ((note_key >= tone->min) && (tone->max >= note_key)) {
            voice_idx = VOICE_SLOT_NONE;
            if (channel->mono != 0) {
                voice_idx = 0;
                while (1) {
                    if (channel_key == audio_voice_records[voice_idx].channel) {
                        break;
                    }
                    if (++voice_idx >= audio_voice_count) {
                        voice_idx = VOICE_SLOT_NONE;
                        break;
                    }
                }
                if (voice_idx != VOICE_SLOT_NONE) {
                    if (audio_voice_records[voice_idx].slot_state == VOICE_SLOT_FREE) {
                        sound_reset_indexed_voice_envelope(voice_idx);
                        SpuSetKey(SPU_OFF, audio_voice_masks[voice_idx]);
                    } else {
                        reuse_active_mono = 1;
                    }
                } else {
                    voice_idx = 0;
                    while (1) {
                        if (SpuGetKeyStatus(audio_voice_masks[voice_idx]) == SPU_OFF) {
                            break;
                        }
                        if (++voice_idx >= audio_voice_count) {
                            voice_idx = VOICE_SLOT_NONE;
                            break;
                        }
                    }
                    if (voice_idx == VOICE_SLOT_NONE) {
                        voice_idx = 0;
                        while (1) {
                            voice_status = SpuGetKeyStatus(audio_voice_masks[voice_idx]);
                            if (voice_status == SPU_OFF_ENV_ON) {
                                break;
                            }
                            if (voice_status == SPU_OFF) {
                                break;
                            }
                            if (++voice_idx >= audio_voice_count) {
                                voice_idx = VOICE_SLOT_NONE;
                                break;
                            }
                        }
                    }
                }
                if (channel->portamento_time != 0) {
                    glide_note = channel->last_note & MIDI_DATA_MASK;
                    start_note = glide_note;
                    prev_note = channel->last_note;
                    channel->portamento_offset = 0;
                    if (prev_note < note_key) {
                        channel->portamento_span = ((note & 0xFF) - channel->last_note) << 7;
                        channel->portamento_rising = GLIDE_UP;
                        channel->portamento_step = (channel->portamento_span * 4) / channel->portamento_time;
                    } else if (prev_note == note_key) {
                        channel->portamento_step = 0;
                        start_note = (u8)note;
                    } else {
                        channel->portamento_span = (channel->last_note - (note & 0xFF)) << 7;
                        channel->portamento_rising = GLIDE_DOWN;
                        channel->portamento_step = (channel->portamento_span * 4) / channel->portamento_time;
                    }
                } else {
                    channel->portamento_offset = 0;
                }
            } else {
                if (channel->portamento_time != 0) {
                    u32 previous_note;
                    glide_note = channel->last_note & MIDI_DATA_MASK;
                    start_note = glide_note;
                    previous_note = channel->last_note;
                    channel->portamento_offset = 0;
                    if (previous_note < note_key) {
                        channel->portamento_span = ((note & 0xFF) - channel->last_note) << 7;
                        channel->portamento_rising = GLIDE_UP;
                        channel->portamento_step = (channel->portamento_span * 4) / channel->portamento_time;
                    } else if (previous_note == note_key) {
                        channel->portamento_step = 0;
                        start_note = (u8)note;
                    } else {
                        channel->portamento_span = (channel->last_note - (note & 0xFF)) << 7;
                        channel->portamento_rising = GLIDE_DOWN;
                        channel->portamento_step = (channel->portamento_span * 4) / channel->portamento_time;
                    }
                } else {
                    channel->portamento_offset = 0;
                }
            }
            if (voice_idx == VOICE_SLOT_NONE) {
                voice_idx = 0;
                while (1) {
                    if (SpuGetKeyStatus(audio_voice_masks[voice_idx]) == SPU_OFF) {
                        break;
                    }
                    if (++voice_idx >= audio_voice_count) {
                        voice_idx = VOICE_SLOT_NONE;
                        break;
                    }
                }
                if (voice_idx == VOICE_SLOT_NONE) {
                    voice_idx = 0;
                    while (1) {
                        voice_status = SpuGetKeyStatus(audio_voice_masks[voice_idx]);
                        if (voice_status == SPU_OFF_ENV_ON) {
                            break;
                        }
                        if (voice_status == SPU_OFF) {
                            break;
                        }
                        if (++voice_idx >= audio_voice_count) {
                            voice_idx = VOICE_SLOT_NONE;
                            break;
                        }
                    }
                    if (voice_idx == VOICE_SLOT_NONE) {
                        s32 voice_search_limit;

                        voice_idx = 0;
                        match_channel = channel_key;
                        match_note = note & 0xFF;
                        voice_search_limit = D_80073734_late[0];
                        while (1) {
                            if ((match_channel == audio_voice_records[voice_idx].channel) &&
                                (audio_voice_records[voice_idx].note == match_note)) {
                                break;
                            }
                            if (++voice_idx >= voice_search_limit) {
                                voice_idx = VOICE_SLOT_NONE;
                                break;
                            }
                        }
                        if (voice_idx == VOICE_SLOT_NONE) {
                            voice_idx = 0;
                            voice_search_limit = D_80073734_late[0];
                            while (1) {
                                if (audio_voice_records[voice_idx].slot_state == VOICE_SLOT_FREE) {
                                    break;
                                }
                                if (++voice_idx >= voice_search_limit) {
                                    voice_idx = VOICE_SLOT_NONE;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (voice_idx != VOICE_SLOT_NONE) {
                voice = &audio_voice_records[voice_idx];
                if (channel->mono == 0) {
                    sound_reset_indexed_voice_envelope(voice_idx);
                    SpuSetKey(SPU_OFF, audio_voice_masks[voice_idx]);
                    noop_voice_start_notification(voice_idx, note & 0xFF, channel_id, audio_voice_request.volume.left,
                                                  audio_voice_request.volume.right);
                }
                entry_idx = 0;
                sample_offset = 0;
                bank_bytes = audio_bank_slots[audio_current_bank_slot].source;
                sample_sizes = (u16 *)((bank_bytes + (bank_header->header.ps << VAB_TONE_BLOCK_SHIFT)) +
                                       sizeof(SoundBankData));
                sample_id = tone->vag;
                for (; entry_idx < sample_id; entry_idx++) {
                    sample_offset += *sample_sizes;
                    sample_sizes++;
                }
                audio_voice_request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_VOLMODEL | SPU_VOICE_VOLMODER |
                                           SPU_VOICE_NOTE | SPU_VOICE_SAMPLE_NOTE | SPU_VOICE_WDSA |
                                           SPU_VOICE_ADSR_AMODE | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
                audio_voice_request.volmode.left = SPU_VOICE_DIRECT;
                audio_voice_request.volmode.right = SPU_VOICE_DIRECT;
                audio_voice_request.voice = audio_voice_masks[voice_idx];
                sample_offset <<= VAB_SAMPLE_UNIT_SHIFT;
                audio_voice_request.addr =
                    audio_bank_slots[audio_current_bank_slot].transfer.spu_address + sample_offset;
                adsr1 = tone->adsr1;
                audio_voice_request.adsr1 = adsr1;
                voice->adsr1 = adsr1;
                adsr2 = tone->adsr2;
                audio_voice_request.adsr2 = adsr2;
                voice->adsr2 = adsr2;
                if (tone->adsr1 & VAB_EXP_ATTACK_TEST_BIT) {
                    audio_voice_request.a_mode = SPU_VOICE_EXPIncN;
                } else {
                    audio_voice_request.a_mode = SPU_VOICE_LINEARIncN;
                }
                voice->attack_mode = audio_voice_request.a_mode;
                channel->last_note = note;
                channel->last_velocity = velocity;
                voice->center_note = tone->center;
                voice->center_fine = tone->shift;
                voice->pitch_bend_down = tone->pbmin;
                voice->pitch_bend_up = tone->pbmax;
                voice->index = voice_idx;
                voice->program_id = program_id;
                voice->tone_index = tone_idx;
                voice->note = start_note & MIDI_DATA_MASK;
                voice->base_note = start_note & MIDI_DATA_MASK;
                voice->channel = channel_key;
                voice->slot_state = VOICE_SLOT_IN_USE;
                channel->vibrato_offset = 0;
                voice->program_volume = program->mvol;
                voice->program_pan = program->mpan;
                voice->tone_volume = tone->vol;
                tone_pan = tone->pan;
                voice->velocity_flags = velocity;
                voice->vibrato_phase = 0;
                voice->vibrato_delay_ticks = 0;
                voice->vibrato_ramp_ticks = 0;
                voice->tone_pan = tone_pan;
                voice->vibrato_delay = channel->note_vibrato_delay;
                voice->vibrato_rate = channel->note_vibrato_rate;
                voice->vibrato_depth_step = channel->note_vibrato_depth_step;
                voice->vibrato_target_depth = channel->note_vibrato_target_depth;
                voice->vibrato_ramp_length = channel->note_vibrato_ramp_length;
                vibrato_configured = channel->note_vibrato_configured;
                voice->vibrato_depth = 0;
                voice->vibrato_offset = 0;
                voice->tremolo_phase = 0;
                voice->tremolo_delay_ticks = 0;
                voice->tremolo_ramp_ticks = 0;
                voice->vibrato_configured = vibrato_configured;
                voice->tremolo_delay = channel->tremolo_delay;
                voice->tremolo_rate = channel->tremolo_rate;
                voice->tremolo_depth_step = channel->tremolo_depth_step;
                voice->tremolo_target_depth = channel->tremolo_target_depth;
                voice->tremolo_ramp_length = channel->tremolo_ramp_length;
                voice->tremolo_configured = channel->tremolo_configured;
                voice->tremolo_depth = 0;
                voice->tremolo_offset = 0;
                audio_compute_voice_stereo_volumes(&audio_voice_records[voice_idx],
                                                   &audio_channel_controls[channel_id]);
                audio_voice_request.volume.left = voice->left_volume;
                audio_voice_request.volume.right = voice->right_volume;
                voice->sustain_hold = channel->sustain_hold;
                voice->note = note & MIDI_DATA_MASK;
                voice->pitch_bend = channel->pitch_bend;
                voice->last_pitch_bend = PITCH_BEND_UNCACHED;
                if (channel->start_at_plain_pitch < MIDI_SWITCH_ON_MIN) {
                    s32 semitone;
                    s16 pitch = voice->vibrato_offset + (channel->vibrato_offset + channel->portamento_offset);
                    pitch += (voice->base_note << 7) + audio_compute_pitch_bend_offset(voice, channel->pitch_bend);
                    semitone = pitch >> 7;
                    pitch = (pitch & SPU_FINE_NOTE_MAX) + (semitone << 8);
                    audio_voice_request.note = pitch;
                } else {
                    channel->pitch_bend = PITCH_BEND_CENTER;
                    audio_voice_request.note = start_note << 8;
                }
                if (tone->shift != 0) {
                    voice_packed_tone[0] = ((tone->center - 1) << 8) | (SPU_FINE_NOTE_MAX - tone->shift);
                } else {
                    voice_packed_tone[0] = tone->shift | (tone->center << 8);
                }
                if (reuse_active_mono == 0) {
                    SpuSetKeyOnWithAttr(&audio_voice_request);
                }
                if (channel->reverb == CHANNEL_REVERB_USE_TONE) {
                    if (tone->mode & VAB_TONE_REVERB) {
                        do {
                            SpuSetReverbVoice(SPU_ON, audio_voice_masks[voice_idx]);
                        } while (!(SpuGetReverbVoice() & audio_voice_masks[voice_idx]));
                    } else {
                        do {
                            SpuSetReverbVoice(SPU_OFF, audio_voice_masks[voice_idx]);
                        } while (SpuGetReverbVoice() & audio_voice_masks[voice_idx]);
                    }
                } else if (channel->reverb != CHANNEL_REVERB_OFF) {
                    do {
                        SpuSetReverbVoice(SPU_ON, audio_voice_masks[voice_idx]);
                    } while (!(SpuGetReverbVoice() & audio_voice_masks[voice_idx]));
                } else {
                    do {
                        SpuSetReverbVoice(SPU_OFF, audio_voice_masks[voice_idx]);
                    } while (SpuGetReverbVoice() & audio_voice_masks[voice_idx]);
                }
            }
        }
        tone_idx++;
    } while (tone_idx < program->tones);
}
