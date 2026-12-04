#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus/data.h"
#include "slus.h"
#include "sdk/libspu.h"

/* D_80084960: per-request channel record, stride 0x9C */


/* D_80086A40: stride 0x1C */
typedef struct Slot {
    u8 pad00[4];
    /* 0x04 */ u8 *f04;
    u8 pad08[0x10 - 0x08];
    /* 0x10 */ s32 f10;
    u8 pad14[0x1C - 0x14];
} Slot;

/* event record, stride 0x20, at song + 0x820 */
typedef struct Ev {
    u8 pad00;
    /* 0x01 */ u8 f01;
    /* 0x02 */ u8 f02;
    /* 0x03 */ u8 f03;
    /* 0x04 */ u8 f04;
    /* 0x05 */ u8 f05;
    /* 0x06 */ u8 f06;
    /* 0x07 */ u8 f07;
    u8 pad08[4];
    /* 0x0C */ u8 f0C;
    /* 0x0D */ u8 f0D;
    u8 pad0E[2];
    /* 0x10 */ u16 f10;
    /* 0x12 */ u16 f12;
    u8 pad14[2];
    /* 0x16 */ s16 f16;
    u8 pad18[8];
} Ev;

typedef struct Hdr {
    /* 0x00 */ u8 f00;
    /* 0x01 */ u8 f01;
    u8 pad02[2];
    /* 0x04 */ u8 f04;
} Hdr;

typedef struct Song {
    u8 pad00[0x12];
    /* 0x12 */ u16 f12;
} Song;

extern AudioChannelControl audio_channel_controls[16];
extern Slot audio_bank_slots[16];
extern s32 D_80073734_late[4] __asm__("D_80073734");  /* second view: retail hoists the base per voice loop */


/* Allocates or reuses voices for matching tones and applies channel note settings. */
void start_channel_note(u8 channel_id, s16 note, u8 velocity)
{
    u8 tone_pan;
    u8 channel_param_5d;
    s32 stack_pad[6];
    u16 tone_idx;
    s32 program_count;
    s32 program_limit;
    u16 program_id;
    u8 *song_data;
    Song *song;
    Hdr *program;
    s32 voice_held;
    u32 note_key;
    u16 channel_key;
    AudioChannelControl *channel;
    Ev *tone;
    SoundVoiceRecord *voice;
    u8 *program_data;
    u16 *sample_sizes;
    s16 start_note;
    s16 voice_idx;
    s32 entry_idx;
    s32 sample_offset;
    s16 sample_id;
    s32 voice_status;
    u32 prev_note;
    s32 glide_note;
    s32 match_note;
    u32 match_channel;
    u16 adsr1;
    u16 adsr2;

    program_count = 0;
    entry_idx = 0;
    channel = &audio_channel_controls[channel_id];
    song = (Song *)audio_bank_slots[audio_current_bank_slot[0]].f04;
    program_id = channel->f00;
    song_data = (u8 *)song;
    if ((s32)program_id != 0) {
        program_limit = program_id;
        program_data = song_data;
        do {
            if (program_data[0x20] != 0) {
                program_count++;
            }
            program_data += 0x10;
            entry_idx++;
        } while (entry_idx < program_limit);
    }
    program = (Hdr *)(song_data + (program_id * 0x10 + 0x20));
    start_note = (u8) note;
    tone_idx = 0;
    if (program->f00 == 0) {
        return;
    }
    note_key = note & 0xFF;
    channel_key = channel_id;
    do {
        tone = (Ev *)(song_data + (((program_count * 0x10 + tone_idx) << 5) + 0x820));
        voice_held = 0;
        if ((note_key >= tone->f06) && (tone->f07 >= note_key)) {
            voice_idx = -1;
            if (channel->f98 != 0) {
                voice_idx = 0;
                while (1) {
                    if (channel_key == audio_voice_records[voice_idx].channel) {
                        break;
                    }
                    if (++voice_idx >= audio_voice_count[0]) {
                        voice_idx = -1;
                        break;
                    }
                }
                if (voice_idx != -1) {
                    if (audio_voice_records[voice_idx].active == 0) {
                        sound_reset_indexed_voice_envelope(voice_idx);
                        SpuSetKey(0, audio_voice_masks[voice_idx]);
                    } else {
                        voice_held = 1;
                    }
                } else {
                    voice_idx = 0;
                    while (1) {
                        if (SpuGetKeyStatus(audio_voice_masks[voice_idx]) == 0) {
                            break;
                        }
                        if (++voice_idx >= audio_voice_count[0]) {
                            voice_idx = -1;
                            break;
                        }
                    }
                    if (voice_idx == -1) {
                        voice_idx = 0;
                        while (1) {
                            voice_status = SpuGetKeyStatus(audio_voice_masks[voice_idx]);
                            if (voice_status == 2) {
                                break;
                            }
                            if (voice_status == 0) {
                                break;
                            }
                            if (++voice_idx >= audio_voice_count[0]) {
                                voice_idx = -1;
                                break;
                            }
                        }
                    }
                }
                if (channel->portamento_time != 0) {
                    glide_note = channel->f5C & 0x7F;
                    start_note = (u8) glide_note;
                    prev_note = channel->f5C;
                    channel->portamento_offset = 0;
                    if (prev_note < note_key) {
                        channel->portamento_span = ((note & 0xFF) - channel->f5C) << 7;
                        channel->portamento_rising = 1;
                        channel->portamento_step = (channel->portamento_span * 4) / channel->portamento_time;
                    } else if (prev_note == note_key) {
                        channel->portamento_step = 0;
                        start_note = (u8) note;
                    } else {
                        channel->portamento_span = (channel->f5C - (note & 0xFF)) << 7;
                        channel->portamento_rising = 0;
                        channel->portamento_step = (channel->portamento_span * 4) / channel->portamento_time;
                    }
                } else {
                    channel->portamento_offset = 0;
                }
            } else {
                if (channel->portamento_time != 0) {
                    u32 previous_note;
                    glide_note = channel->f5C & 0x7F;
                    start_note = (u8) glide_note;
                    previous_note = channel->f5C;
                    channel->portamento_offset = 0;
                    if (previous_note < note_key) {
                        channel->portamento_span = ((note & 0xFF) - channel->f5C) << 7;
                        channel->portamento_rising = 1;
                        channel->portamento_step = (channel->portamento_span * 4) / channel->portamento_time;
                    } else if (previous_note == note_key) {
                        channel->portamento_step = 0;
                        start_note = (u8) note;
                    } else {
                        channel->portamento_span = (channel->f5C - (note & 0xFF)) << 7;
                        channel->portamento_rising = 0;
                        channel->portamento_step = (channel->portamento_span * 4) / channel->portamento_time;
                    }
                } else {
                    channel->portamento_offset = 0;
                }
            }
            if (voice_idx == -1) {
                voice_idx = 0;
                while (1) {
                    if (SpuGetKeyStatus(audio_voice_masks[voice_idx]) == 0) {
                        break;
                    }
                    if (++voice_idx >= audio_voice_count[0]) {
                        voice_idx = -1;
                        break;
                    }
                }
                if (voice_idx == -1) {
                    voice_idx = 0;
                    while (1) {
                        voice_status = SpuGetKeyStatus(audio_voice_masks[voice_idx]);
                        if (voice_status == 2) {
                            break;
                        }
                        if (voice_status == 0) {
                            break;
                        }
                        if (++voice_idx >= audio_voice_count[0]) {
                            voice_idx = -1;
                            break;
                        }
                    }
                    if (voice_idx == -1) {
                        voice_idx = 0;
                        match_channel = channel_key;
                        match_note = note & 0xFF;
                        while (1) {
                            if ((match_channel == audio_voice_records[voice_idx].channel)
                                && (audio_voice_records[voice_idx].note == match_note)) {
                                break;
                            }
                            if (++voice_idx >= D_80073734_late[0]) {
                                voice_idx = -1;
                                break;
                            }
                        }
                        if (voice_idx == -1) {
                            voice_idx = 0;
                            while (1) {
                                if (audio_voice_records[voice_idx].active == 0) {
                                    break;
                                }
                                if (++voice_idx >= D_80073734_late[0]) {
                                    voice_idx = -1;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (voice_idx != -1) {
                voice = &audio_voice_records[voice_idx];
                if (channel->f98 == 0) {
                    sound_reset_indexed_voice_envelope(voice_idx);
                    SpuSetKey(0, audio_voice_masks[voice_idx]);
                    noop_voice_start_notification(voice_idx, note & 0xFF, channel_id, audio_voice_request.volume.left, audio_voice_request.volume.right);
                }
                entry_idx = 0;
                sample_offset = 0;
                sample_sizes = (u16 *)((audio_bank_slots[audio_current_bank_slot[0]].f04 + (song->f12 << 9)) + 0x820);
                sample_id = tone->f16;
                for (; entry_idx < sample_id; entry_idx++) {
                    sample_offset += *sample_sizes;
                    sample_sizes++;
                }
                audio_voice_request.mask = 0x601EF;
                audio_voice_request.volmode.left = 0;
                audio_voice_request.volmode.right = 0;
                audio_voice_request.voice = audio_voice_masks[voice_idx];
                sample_offset <<= 3;
                audio_voice_request.addr = audio_bank_slots[audio_current_bank_slot[0]].f10 + sample_offset;
                adsr1 = tone->f10;
                audio_voice_request.adsr1 = adsr1;
                voice->adsr1 = adsr1;
                adsr2 = tone->f12;
                audio_voice_request.adsr2 = adsr2;
                voice->adsr2 = adsr2;
                if (tone->f10 & 0x80) {
                    audio_voice_request.a_mode = 5;
                } else {
                    audio_voice_request.a_mode = 1;
                }
                voice->attack_mode = audio_voice_request.a_mode;
                channel->f5C = note;
                channel->f10 = velocity;
                voice->center_note = tone->f04;
                voice->center_fine = tone->f05;
                voice->pitch_bend_down = tone->f0C;
                voice->pitch_bend_up = tone->f0D;
                voice->index = voice_idx;
                voice->program_id = program_id;
                voice->unk_08 = tone_idx;
                voice->note = start_note & 0x7F;
                voice->base_note = start_note & 0x7F;
                voice->channel = channel_key;
                voice->active = 1;
                channel->vibrato_offset = 0;
                voice->program_volume = program->f01;
                voice->program_pan = program->f04;
                voice->tone_volume = tone->f02;
                tone_pan = tone->f03;
                voice->velocity_flags = velocity;
                voice->vibrato_phase = 0;
                voice->vibrato_delay_ticks = 0;
                voice->vibrato_ramp_ticks = 0;
                voice->tone_pan = tone_pan;
                voice->vibrato_delay = channel->f6C;
                voice->vibrato_rate = channel->f6E;
                voice->vibrato_depth_step = channel->f70;
                voice->vibrato_target_depth = channel->f68;
                voice->vibrato_ramp_length = channel->f6D;
                channel_param_5d = channel->f5D;
                voice->vibrato_depth = 0;
                voice->vibrato_offset = 0;
                voice->tremolo_phase = 0;
                voice->tremolo_delay_ticks = 0;
                voice->tremolo_ramp_ticks = 0;
                voice->unk_24 = channel_param_5d;
                voice->tremolo_delay = channel->f88;
                voice->tremolo_rate = channel->f8A;
                voice->tremolo_depth_step = channel->f8C;
                voice->tremolo_target_depth = channel->f84;
                voice->tremolo_ramp_length = channel->f89;
                voice->unk_40 = channel->f78;
                voice->tremolo_depth = 0;
                voice->tremolo_offset = 0;
                audio_compute_voice_stereo_volumes(&audio_voice_records[voice_idx], &audio_channel_controls[channel_id]);
                audio_voice_request.volume.left = voice->left_volume;
                audio_voice_request.volume.right = voice->right_volume;
                voice->sustain_hold = channel->f18;
                voice->note = note & 0x7F;
                voice->unk_74 = channel->f1C;
                voice->last_pitch_bend = -1;
                if (channel->f28 < 0x40) {
                    s32 semitone;
                    s16 pitch = voice->vibrato_offset + ((u16)channel->vibrato_offset + channel->portamento_offset);
                    pitch = pitch + ((voice->base_note << 7) + audio_compute_pitch_bend_offset(voice, channel->f1C));
                    semitone = ((s32)(pitch << 16)) >> 23;
                    pitch = (pitch & 0x7F) + (semitone << 8);
                    audio_voice_request.note = pitch;
                } else {
                    channel->f1C = 0x40;
                    audio_voice_request.note = start_note << 8;
                }
                if (tone->f05 != 0) {
                    voice_packed_tone[0] = ((tone->f04 - 1) << 8) | (0x7F - tone->f05);
                } else {
                    voice_packed_tone[0] = tone->f05 | (tone->f04 << 8);
                }
                if (voice_held == 0) {
                    apply_voice_attributes_and_key_on(&audio_voice_request);
                }
                if (channel->f30 == 0) {
                    if (tone->f01 & 4) {
                        do {
                            set_reverb_voice_mask(1, audio_voice_masks[voice_idx]);
                        } while (!(get_reverb_voice_mask() & audio_voice_masks[voice_idx]));
                    } else {
                        do {
                            set_reverb_voice_mask(0, audio_voice_masks[voice_idx]);
                        } while (get_reverb_voice_mask() & audio_voice_masks[voice_idx]);
                    }
                } else if (channel->f30 != 1) {
                    do {
                        set_reverb_voice_mask(1, audio_voice_masks[voice_idx]);
                    } while (!(get_reverb_voice_mask() & audio_voice_masks[voice_idx]));
                } else {
                    do {
                        set_reverb_voice_mask(0, audio_voice_masks[voice_idx]);
                    } while (get_reverb_voice_mask() & audio_voice_masks[voice_idx]);
                }
            }
        }
        tone_idx++;
    } while (tone_idx < program->f00);
}
