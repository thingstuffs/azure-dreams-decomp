#ifndef ENGINE_AUDIO_SEQUENCE_H
#define ENGINE_AUDIO_SEQUENCE_H
#include "engine/audio/sequence_control.h"
/* Prototypes of the functions defined in src/engine/audio/sequence/. */

#include "common.h"
#include "engine/audio/channel_voice.h"
#include "engine/audio/midi.h"
#include "sdk/libsnd.h"
#include "sdk/libspu.h"

/* The VAB program directory has 128 entries. Only populated programs have
 * tone groups, each with 16 entries. The sample sizes follow the last group. */
typedef struct SoundBankData {
    VabHdr header;
    ProgAtr programs[128];
    VagAtr tones[0];
} SoundBankData;

/* SoundSequenceSlot.state, and what get_sequence_play_state returns */
enum SequenceSlotState {
    SEQUENCE_SLOT_FREE = 0,
    SEQUENCE_SLOT_PLAYS = 1,
    SEQUENCE_SLOT_LOADED = 2,
    SEQUENCE_SLOT_ENDED = 3, /* all tracks are at their end */
    SEQUENCE_SLOT_PAUSED = 4
};

/* AudioChannelControl.sustain_hold and the copy in SoundVoiceRecord. */
enum SequenceSustain { SEQUENCE_PEDAL_UP = 0, SEQUENCE_PEDAL_DOWN = 1 };

/* Shared 0x9C-byte entry of audio_channel_controls. The modulation loop passes
 * each entry to sound_step_clamped_signed_ramp; start_channel_note uses the
 * same table for note settings. */
typedef struct AudioChannelControl {
    /* 0x00 */ s32 program; /* program number the sequence gave the channel; start_channel_note keeps its low halfword */
    /* 0x04 */ s32 pan; /* pan term read by audio_compute_voice_stereo_volumes */
    /* 0x08 */ s32 modulation;
    /* 0x0C */ s32 volume;
    /* 0x10 */ s32 last_velocity; /* written with each note, not read */
    /* 0x14 */ s32 expression;
    /* 0x18 */ s32 sustain_hold;
    /* 0x1C */ s32 pitch_bend;
    /* 0x20 */ s32 f20;
    /* 0x24 */ s32 f24;
    /* 0x28 */ u32 start_at_plain_pitch; /* below 0x40 a note starts with the bend and portamento offsets, else on the plain pitch of its start note, and the channel bend is set to the centre */
    /* 0x2C */ s32 volume_squaring;
    /* 0x30 */ u8 reverb; /* MIDI_CONTROL_REVERB */
    u8 pad31[0x34 - 0x31];
    /* 0x34 */ s32 vibrato_rising;
    /* 0x38 */ s16 vibrato_step;
    /* 0x3A */ s16 vibrato_offset;
    u8 pad3C[0x40 - 0x3C];
    /* 0x40 */ s16 vibrato_limit;
    u8 pad42[2];
    /* 0x44 */ s32 vibrato_divisor;
    /* 0x48 */ u32 vibrato_mode;
    /* 0x4C */ u8 tone_operation; /* enum ToneOperation */
    /* 0x4D */ u8 nrpn_high;
    /* 0x4E */ u8 tone_value;
    u8 pad4F;
    /* 0x50 */ s16 portamento_time;
    /* 0x52 */ u16 portamento_offset;
    /* 0x54 */ s16 portamento_step;
    /* 0x56 */ u16 portamento_span;
    /* 0x58 */ s32 portamento_rising;
    /* 0x5C */ u8 last_note; /* where portamento to the next note starts */
    /* 0x5D */ u8 note_vibrato_configured; /* set with the depth, copied to the voice and not read there */
    u8 pad5E;
    /* 0x5F */ u8 note_vibrato_delay_ticks; /* this and the next two are cleared with the channel and not read: the voice counts for itself */
    /* 0x60 */ u8 note_vibrato_phase;
    /* 0x61 */ u8 note_vibrato_ramp_ticks;
    u8 pad62[2];
    /* 0x64 */ s32 note_vibrato_depth; /* set together with the target, not read */
    /* 0x68 */ s32 note_vibrato_target_depth; /* the voice ramps to it */
    /* 0x6C */ u8 note_vibrato_delay;
    /* 0x6D */ u8 note_vibrato_ramp_length;
    /* 0x6E */ u8 note_vibrato_rate;
    u8 pad6F;
    /* 0x70 */ s32 note_vibrato_depth_step;
    u8 pad74[0x78 - 0x74];
    /* 0x78 */ u8 tremolo_configured; /* as note_vibrato_configured */
    u8 pad79;
    /* 0x7A */ u8 tremolo_delay_ticks; /* this and the next two are cleared with the channel and not read */
    /* 0x7B */ u8 tremolo_phase;
    /* 0x7C */ u8 tremolo_ramp_ticks;
    u8 pad7D[3];
    /* 0x80 */ s32 tremolo_depth; /* set together with the target, not read */
    /* 0x84 */ s32 tremolo_target_depth;
    /* 0x88 */ u8 tremolo_delay;
    /* 0x89 */ u8 tremolo_ramp_length;
    /* 0x8A */ u8 tremolo_rate;
    u8 pad8B;
    /* 0x8C */ s32 tremolo_depth_step;
    u8 pad90[4];
    /* 0x94 */ s32 f94;
    /* 0x98 */ u8 mono; /* nonzero: a new note takes the voice the channel already has */
    u8 pad99[0x9C - 0x99];
} AudioChannelControl;

enum ChannelGlideDirection { GLIDE_DOWN = 0, GLIDE_UP = 1 };

/* AudioChannelControl.reverb overrides the tone setting for new notes. */
enum ChannelReverb {
    CHANNEL_REVERB_USE_TONE = 0, /* Follow the reverb bit in the selected tone */
    CHANNEL_REVERB_OFF = 1, /* Force reverb off even for a tone that requests it */
    CHANNEL_REVERB_ON_MIN = 2, /* All controller values from here up force reverb on */
};

#define AUDIO_CHANNEL_COUNT 16
#define VOICE_EFFECT_CHANNEL 0x11 /* Keep effect voices outside the channel modulation and sequence reset loops */
extern AudioChannelControl audio_channel_controls[AUDIO_CHANNEL_COUNT];

void apply_tone_parameter_command(AudioChannelControl *command);

enum VoiceSlotState {
    VOICE_SLOT_FREE = 0,
    VOICE_SLOT_IN_USE = 1,
    VOICE_SLOT_ENV_OFF_SEEN = 2
};

/* One of the 24 sound voices of audio_voice_records (0x78 bytes): start_voice_on_channel, start_channel_note,
 * audio_configure_explicit_voice and start_sound_effect_program_voices fill it when a note sounds, the volume
 * refreshers read its channel and volumes, audio_update_voice_vibrato steps its vibrato, and the reset loops mark it
 * inactive.  Members keep unk_ names where no reader shows their meaning. */
typedef struct SoundVoiceRecord {
    /* 0x00 */ u16 index; /* this voice's index; the reset loop stores it, the pitch update indexes the SPU voice table with it */
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ u16 program_id;
    /* 0x06 */ u16 channel; /* audio_channel_controls index; 0x10 and above means no sequence channel */
    /* 0x08 */ s16 tone_index;
    /* 0x0A */ u16 note;
    /* 0x0C */ u16 base_note; /* pitch base: shifted left by seven before the channel offsets are added */
    /* 0x0E */ u8 pad_0E[0x2];
    /* 0x10 */ u16 left_volume; /* passed to sound_set_indexed_voice_volumes */
    /* 0x12 */ u16 right_volume;
    /* 0x14 */ u8 program_volume;
    /* 0x15 */ u8 tone_volume;
    /* 0x16 */ u8 program_pan;
    /* 0x17 */ u8 tone_pan;
    /* 0x18 */ s16 pan;
    /* 0x1A */ u16 slot_state; /* enum VoiceSlotState. A second silent envelope check frees the slot. */
    /* 0x1C */ u8 velocity_flags;
    /* 0x1D */ u8 sustain_hold;
    /* 0x1E */ u8 pad_1E[0x2];
    /* 0x20 */ u8 pitch_bend_up;
    /* 0x21 */ u8 pitch_bend_down;
    /* 0x22 */ u8 center_note;
    /* 0x23 */ u8 center_fine;
    /* 0x24 */ u8 vibrato_configured; /* copied from the channel, not read */
    /* 0x25 */ s8 vibrato_restart; /* cleared on each vibrato step */
    /* 0x26 */ u8 vibrato_delay_ticks; /* counts up to vibrato_delay before the vibrato starts */
    /* 0x27 */ s8 vibrato_phase; /* triangle phase, advanced by vibrato_rate */
    /* 0x28 */ u8 vibrato_ramp_ticks; /* counts up to vibrato_ramp_length while the depth ramps */
    /* 0x29 */ u8 pad_29[0x3];
    /* 0x2C */ s32 vibrato_depth;
    /* 0x30 */ s32 vibrato_target_depth; /* zero: no vibrato */
    /* 0x34 */ u8 vibrato_delay;
    /* 0x35 */ u8 vibrato_ramp_length;
    /* 0x36 */ u8 vibrato_rate;
    /* 0x37 */ u8 pad_37;
    /* 0x38 */ s32 vibrato_depth_step;
    /* 0x3C */ s32 vibrato_offset;
    /* 0x40 */ u8 tremolo_configured; /* copied from the channel, not read */
    /* 0x41 */ u8 tremolo_restart; /* cleared when the delay has passed, not read */
    /* 0x42 */ u8 tremolo_delay_ticks;
    /* 0x43 */ s8 tremolo_phase;
    /* 0x44 */ u8 tremolo_ramp_ticks;
    /* 0x45 */ u8 pad_45[0x3];
    /* 0x48 */ s32 tremolo_depth;
    /* 0x4C */ s32 tremolo_target_depth;
    /* 0x50 */ u8 tremolo_delay;
    /* 0x51 */ u8 tremolo_ramp_length;
    /* 0x52 */ u8 tremolo_rate;
    /* 0x53 */ u8 pad_53;
    /* 0x54 */ s32 tremolo_depth_step;
    /* 0x58 */ s32 tremolo_offset;
    /* 0x5C */ u16 bank_id;
    /* 0x5E */ u8 pad_5E[0x2];
    /* 0x60 */ s32 adsr1; /* SPU ADSR words kept for the envelope restart */
    /* 0x64 */ s32 adsr2;
    /* 0x68 */ s32 attack_mode;
    /* 0x6C */ s16 applied_tremolo_offset;
    /* 0x6E */ u8 pad_6E[0x2];
    /* 0x70 */ s32 last_pitch_bend;
    /* 0x74 */ s32 pitch_bend; /* the pitch bend of the channel when the note starts; copied, not read */
} SoundVoiceRecord;

/* audio_sequence_note_off sets this bit in velocity_flags for pedal release to test. */
#define VOICE_NOTE_OFF_PENDING 0x80

/* SoundVoiceRecord.last_pitch_bend caches the channel bend or marks it unknown. */
enum PitchBend {
    PITCH_BEND_UNCACHED = -1, /* Force the next pitch update by invalidating the saved bend */
    PITCH_BEND_CENTER = 0x40, /* Apply no pitch offset at the center of the bend range */
};

/* SoundVoiceRecord.pan combines bank, program, tone and channel pan on a seven-bit scale. */
enum AudioPan {
    AUDIO_PAN_MIN = 0, /* Clamp the pan to the left edge to silence the right channel */
    AUDIO_PAN_CENTER = 0x40, /* Balance left and right equally before applying the channel gains */
    AUDIO_PAN_MAX = 0x7F, /* Clamp excessive pan to the rightmost position */
    AUDIO_PAN_LIMIT = 0x80, /* Clamp pan values at or above this exclusive upper bound */
};

extern SoundVoiceRecord audio_voice_records[SPU_VOICE_COUNT];

/* One of the 32 sequence tracks of audio_sequence_tracks (0x50 bytes): init_audio_sequence_tracks sets up the
 * tracks of the sequence, the reset loop marks all of them finished, dispatch_sequence_event reads the next event
 * through read_sequence_byte, the meta-event handler sets the tempo and marks the end of a track, and the tick loop
 * steps each active track. */
typedef struct SequenceTrack {
    /* 0x00 */ u32 position; /* sequence read position */
    /* 0x04 */ s32 loop_position;
    /* 0x08 */ s32 loop_count; /* loop repeat count; 0x7F repeats without end */
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ u32 delay_ticks; /* event delay in ticks; the timing-division scaler divides it unsigned */
    /* 0x14 */ s32 loop_delay_ticks;
    /* 0x18 */ s32 length;
    /* 0x1C */ s32 end_position;
    /* 0x20 */ u32 tempo; /* the tempo meta event stores the value of tick_step here too; no routine reads it later */
    /* 0x24 */ u32 tick_step;
    /* 0x28 */ s32 unk_28;
    /* 0x2C */ s32 track_finished; /* set by the end-of-track meta event */
    /* 0x30 */ s32 loop_track_finished;
    /* 0x34 */ s32 time_signature;
    /* 0x38 */ s32 track_start_position;
    /* 0x3C */ s32 tick_accumulator;
    /* 0x40 */ s32 delay_remainder;
    /* 0x44 */ s32 loop_delay_remainder;
    /* 0x48 */ u8 unk_48;
    /* 0x49 */ u8 using_running_status; /* set while a running status byte is being reused */
    /* 0x4A */ u8 running_status; /* last MIDI status byte; compact sequences keep the last note here */
    /* 0x4B */ u8 loop_running_status;
    /* 0x4C */ u8 channel; /* channel of a compact (KDT) track's events; a MIDI event names its own */
    /* 0x4D */ s8 unk_4D[3];
} SequenceTrack;

/* SequenceTrack.track_finished controls whether the sequencer advances this track. */
enum TrackCompletion {
    TRACK_ACTIVE = 0, /* Advance the track clock and read events when their delays expire */
    TRACK_FINISHED = 1, /* Stop advancing this track until it is restarted or a loop restores its state */
};

/* SequenceTrack.using_running_status says how the event reader obtained its status. */
enum RunningStatusUse {
    RUNNING_STATUS_EXPLICIT = 0, /* The event brings its own status byte, or none has been read yet */
    RUNNING_STATUS_REUSED = 1, /* Use the previous status and treat the byte just read as data */
    RUNNING_STATUS_UNINITIALIZED = 0xFF, /* Mark the reader as reset before any event has been decoded */
};

#define SEQUENCE_TRACK_COUNT 32
extern SequenceTrack audio_sequence_tracks[SEQUENCE_TRACK_COUNT];

/* The 0x4B format starts its first track at +0x50, after the length table. */
typedef struct PackedSequenceHeader {
    u8 format;
    u8 magic_tail[3]; /* "DT " after the K of format: SEQUENCE_MAGIC_KDT */
    s32 stream_limit;
    s32 timing_division;
    s32 track_count;
    u16 track_lengths[32];
} PackedSequenceHeader;

s32 audio_compute_pitch_bend_offset(SoundVoiceRecord *voice, u32 level);
void audio_dispatch_midi_event(SequenceTrack *track, s32 status, s32 first_data, s32 second_data);
s32 play_compact_sequence_event(SequenceTrack *track);
s32 dispatch_sequence_event(SequenceTrack *stream);
void handle_sequence_meta_event(SequenceTrack *track, s32 event_type);
s32 read_sequence_byte(SequenceTrack *reader);
void scale_value_with_remainder(SequenceTrack *track);

void sound_apply_indexed_voice_envelope(s32 table_index, SoundVoiceRecord *voice);

/* UNION: a sequence is known by its first word (claim_free_sequence_slot); the SEQp and MThd formats are read byte by byte
 * (read_sequence_byte), and the KDT format starts with a packed header (init_sequence_playback) and is read byte by byte
 * after it (play_compact_sequence_event). */
typedef union SequenceData {
    u32 identifier;
    u8 bytes[4]; /* the first of all bytes of the sequence */
    PackedSequenceHeader packed;
} SequenceData;

/* One record of an AudioSelectionBlock: a head and the sequence after it. build_record_pointer_table reads the size and keeps
 * the address of the sequence. The other members are as in all 57 records of the files on the disc. */
typedef struct AudioSelectionRecord {
    u32 tag; /* "KDT2" */
    u32 payload_size;
    u32 number; /* place in the block, from 1 */
    u32 zero_0C; /* 0 in every record */
    SequenceData payload[0];
} AudioSelectionRecord;

/* audio_sequence_slots: claim_free_sequence_slot registers a recognized sequence header, and
 * sound_activate_loaded_sequence_slot copies that pointer into audio_sequence_data_base. All table walks use 0x0C-byte
 * records. reset_sound_slots initializes all 16 entries; ordinary callers use the first eight. */
typedef struct SoundSequenceSlot {
    /* 0x00 */ s16 bank_slot; /* -1 marks a free entry */
    /* 0x02 */ s16 state;
    /* 0x04 */ SequenceData *sequence_start; /* recognized sequence header retained by this slot */
    /* 0x08 */ s16 left_gain;
    /* 0x0A */ s16 right_gain;
} SoundSequenceSlot;

/* SoundSequenceSlot.bank_slot identifies its bank or marks the sequence slot free. */
#define SEQUENCE_BANK_SLOT_FREE (-1) /* No sequence uses this entry */

/* SoundSequenceSlot.left_gain and right_gain scale the two output channels. */
#define AUDIO_GAIN_FULL 0x7F /* Reset a sequence output channel to full gain */

/* Resident table at 0x80086C00: 16 records through 0x80086CBF. */
extern SoundSequenceSlot audio_sequence_slots[16];

/* Working sequence bytes; element zero holds the currently selected header. */
extern SequenceData *audio_sequence_data_base;

/* activate_sequence_slot.c */
void activate_sequence_slot(s16 slot_index);

/* audio_apply_channel_control.c */
void audio_apply_channel_control(s16 channel_number, s32 control_number, u32 control_value);

/* audio_configure_explicit_voice.c */
s16 audio_configure_explicit_voice(s16 bank_id, s32 voice_id, s16 center_note, unsigned short center_fine, u16 pitch,
                                   u16 left_volume, u16 right_volume);

/* audio_get_current_bank_tone_record.c */
struct VagAtr;
struct VagAtr *audio_get_current_bank_tone_record(struct AudioChannelControl *command, s32 tone);

/* audio_initialize_resident_sequence.c */
void audio_initialize_resident_sequence(void);

/* audio_compute_voice_stereo_volumes.c */
void audio_compute_voice_stereo_volumes(SoundVoiceRecord *voice, AudioChannelControl *channel);

/* audio_refresh_all_voice_volumes.c */
void audio_refresh_all_voice_volumes(void);

/* audio_refresh_sequence_voice_volumes.c */
void audio_refresh_sequence_voice_volumes(void);

/* audio_reset_sequence_subsystem.c */
void audio_reset_sequence_subsystem(void);

/* audio_reset_sequence_tracks_and_channels.c */
void audio_reset_sequence_tracks_and_channels(void);

/* audio_sequence_note_off.c */
void audio_sequence_note_off(s32 channel, s32 note, s32 unused_velocity);

/* audio_stop_effect_voice.c */
s32 audio_stop_effect_voice(s16 slot_id);

/* audio_update_voice_pitch.c */
void audio_update_voice_pitch(SoundVoiceRecord *voice, s32 force_update);

/* audio_update_voice_tremolo.c */
void audio_update_voice_tremolo(SoundVoiceRecord *voice);

/* close_timer_2_update_event.c */
void close_timer_2_update_event(void);

/* compare_byte_span.c */
s32 compare_byte_span(u8 *p1, u8 *p2, s32 n);

/* decode_fullwidth_text.c */
struct SpritePartTexture;
union CommandSlot *decode_fullwidth_text(struct SpritePartTexture *entries, const char *text, s32 initial_style);

/* find_sequence_magic_after_offset.c */
s32 find_sequence_magic_after_offset(s32 start_index);

/* find_sequence_tag.c */
s32 find_sequence_tag(s32 start_index);

/* get_sequence_play_state.c */
s32 get_sequence_play_state(void);

/* init_sequence_playback.c */
s32 init_sequence_playback(void);

/* open_timer_2_update_event.c */
void open_timer_2_update_event(void);

/* playback_set_next.c */
s32 find_track_and_set_bounds(SequenceTrack *track);

/* read_sequence_data.c */
s32 read_base_128_vlq(SequenceTrack *stream);

u32 read_big_endian_word(SequenceTrack *stream);

int read_sequence_halfword(SequenceTrack *track);

/* key_off_voices_and_reset_reverb.c */
void key_off_voices_and_reset_reverb(void);

/* initialize_audio_sequence_tracks.c */
s32 init_audio_sequence_tracks(void);

/* find_sequence_entry_marker.c */
s32 find_sequence_entry_marker(s32 offset);

/* set_sequence_volume_and_target.c */
void set_sequence_volume_and_target(s32 level);

/* set_sequence_slot_gains.c */
void set_sequence_slot_gains(s16 index, s32 left_gain, s32 right_gain);

/* skip_sequence_vlq_payload.c */
void skip_sequence_vlq_payload(SequenceTrack *stream);

/* sound_activate_loaded_sequence_slot.c */
void sound_activate_loaded_sequence_slot(s16 slot_index, u8 start_playing, s16 sub_id);

/* sound_apply_changed_voice_volume_offsets.c */
void sound_apply_changed_voice_volume_offsets(void);

/* assign_sound_payload_and_release_channel.c */
void assign_sound_payload_and_release_channel(u16 event);

/* sound_free_sequence_slot.c */
void sound_free_sequence_slot(s32 slot_id);

/* sound_reset_indexed_voice_envelope.c */
void sound_reset_indexed_voice_envelope(s32 voice_index);

/* start_sound_effect_program_voices.c */
void start_sound_effect_program_voices(s32 bank_program, s32 note_pitch, u16 left_gain, u16 right_gain,
                                       s32 force_reverb);

/* sound_reset_sequence_slot_to_idle.c */
void sound_reset_sequence_slot_to_idle(s16 slot_index);

/* set_channel_control_and_notify.c */
void set_channel_control_and_notify(u8 index, s32 unused, s32 pitch_bend);

/* sound_step_bipolar_oscillation.c */
void sound_step_bipolar_oscillation(AudioChannelControl *channel);

/* sound_step_clamped_signed_ramp.c */
void sound_step_clamped_signed_ramp(AudioChannelControl *channel);

/* tick_sequences_and_service_voices.c */
long long tick_sequences_and_service_voices(void);

/* sound_update_voice_modulation_slots.c */
void sound_update_voice_modulation_slots(void);

/* start_channel_note.c */
void start_channel_note(u8 channel_id, s16 note, u8 velocity);

/* start_tone_in_free_voice.c */
s16 start_tone_in_free_voice(s16 bank, s16 program, s16 tone, s16 note, s16 fine_note, s16 left_gain, s16 right_gain);

/* stop_timer_2_updates.c */
void stop_timer_2_updates(void);

/* suspend_sequence_slot.c */
void suspend_sequence_slot(s16 slot_index);

/* update_sequence_slot_state.c */
s16 update_sequence_slot_state(s16 entry_index);

typedef struct {
    s32 ticks;
    s32 pad[2];
} AudioMaintenanceCounter;

extern AudioMaintenanceCounter audio_maintenance_ticks;

void audio_update_voice_vibrato(SoundVoiceRecord *voice);

/* The seven-bit audio level sets full scale for volume, expression and fades. */
#define AUDIO_LEVEL_MAX 0x7F /* Use full volume or expression on the seven-bit scale */

/* The high byte of bank_program identifies the sound bank for starting or stopping effects. */
#define EFFECT_BANK_SHIFT 8 /* Pack the bank above the program or recover it when matching voices */

/* The effect selector maps its note index to the packed note_pitch used to match voices. */
enum EffectNotePitch {
    EFFECT_PITCH_SHIFT = 10, /* Advance four notes per index in the packed pitch with eight fractional bits */
    EFFECT_BASE_PITCH = 0x1C00, /* Start effect pitches at note 28 with no fractional pitch */
};

/* The result of play_compact_sequence_event tells the track loop how to advance. */
enum KdtEventResult {
    KDT_READ_DELAY = 0, /* Read a variable-length delay next unless the track has ended */
    KDT_CONTINUE = 1, /* Process another event immediately without consuming a delay */
};

/* Voice selection returns a slot index or a signed failure marker. */
#define VOICE_SLOT_NONE (-1) /* Report that no usable voice was selected */

#endif
