#ifndef SHARED_SOUND_VOLUME_H
#define SHARED_SOUND_VOLUME_H

/* g_volume_scale: three Q15 volume scale factors of the sound code. reset_audio_status sets all three to
 * 0x7FFF. sound_set_voice_gain_scale, sound_set_sequence_volume_scale and sound_set_cd_playback_volume_scale
 * (and set_volume_scale_by_selector with selector 2, 1 or 4) store the option words saved_voice_gain_scale,
 * saved_sequence_volume_scale and saved_cd_playback_volume_scale into [0], [1] and [2] at boot and when the
 * options change; get_volume_scale_by_selector reads them back by the same selector.
 * Each is used as level * g_volume_scale[i] / 32767. [0]: start_scaled_effect_voices, the gain it passes to
 * start_sound_effect_program_voices (starts voices for a program's tones). [1]:
 * apply_scaled_sound_slot_volume, the level of sound_sequence_task, passed to set_sequence_slot_gains (two
 * 7-bit values for sequence entry field22 of sound_playback_state). [2]: apply_scaled_cd_stream_volume, the
 * level of sound_stream_task, passed to set_spu_cd_or_ext_volume (mode 0, value * 256).
 * The size [8] is on purpose: it must be more than 8 bytes or the program does not match. The true extent is
 * not known; it may be a larger block that also holds D_80084810, so [8] does not claim that the bytes from
 * 0x80084810 on belong to this array. */
extern short g_volume_scale[8];

/* Playback state at D_800847D0: the CD request/activation routines move the
 * pending words +10/+14 into +08/+0C and test/set the two leading flag words.
 * The byte tail has both signed and unsigned readers; minority reads retain
 * their explicit cast. Extent 0x34 is the observed layout, not a boundary. */
/* Resident sound playback request/status block.
 * reset_audio_status clears flags and request words before playback service resumes. */
typedef struct SoundPlaybackState {
    /* 0x00 */ unsigned int flags00; /* primary playback status bits; audio reset initializes this word to 0x10 */
    /* 0x04 */ unsigned int flags04; /* secondary playback status bits; audio reset clears this word */
    /* 0x08 */ int stream_start_sector;
    /* 0x0C */ unsigned int stream_end_sector;
    /* 0x10 */ unsigned int pending_start_sector;
    /* 0x14 */ unsigned int pending_end_sector;
    /* 0x18 */ unsigned int paused_sector;
    /* 0x1C */ short stream_attenuation_mode;
    /* 0x1E */ short unk_1E;
    /* 0x20 */ unsigned short bank_index;
    /* 0x22 */ short sequence_slot;
    /* 0x24 */ unsigned char pad_24[2];
    /* 0x26 */ short pending_selection;
    /* 0x28 */ unsigned char cd_mode;
    /* 0x29 */ unsigned char pad_29[3];
    /* 0x2C */ unsigned char cd_filter_file;
    /* 0x2D */ unsigned char cd_filter_channel;
    /* 0x2E */ unsigned char pad_2E[2];
    /* 0x30 */ signed char stream_xa_channel;
    /* 0x31 */ unsigned char pending_xa_channel;
    /* 0x32 */ signed char stream_xa_file;
    /* 0x33 */ unsigned char pending_xa_file;
} SoundPlaybackState;

/* Both D_80084858 and D_800848F8 are passed to the same initializer. Their
 * +00 callback is installed by sound init, then called by the update routine.
 * +08 is scaled by volumeScale before playback; its other role differs by
 * instance, so no universal volume/note name is asserted. */
/* Audio parameter update called with no arguments and no return value.
 * Active fade/ramp updates invoke it after changing the task values. */
typedef void (*sound_task_callback_fn)(void);

/* Installed SoundTask completion functions; both take no arguments. */
#include "engine/audio/slots.h"
void apply_scaled_cd_stream_volume(void);

/* Audio fade and parameter-ramp state for the sequence and CD stream tasks.
 * reset_audio_status calls initialize_audio_ramp_defaults, installs callbacks and sets task-specific limits. */
typedef struct SoundTask {
    /* 0x00 */ sound_task_callback_fn callback; /* applies changed audio values; invoked after each active fade/ramp update */
    /* 0x04 */ int fade_mode; /* primary fade mode: 1 increases, 2 decreases, 3 means upper target reached */
    /* 0x08 */ short fade_level; /* current primary fade value */
    /* 0x0A */ short fade_target; /* upper target for the increasing primary fade */
    /* 0x0C */ int ramp_mode; /* secondary ramp mode: 1 increases, 2 decreases, 3 means clamped */
    /* 0x10 */ short ramp_level; /* current secondary ramp value; increasing updates clamp it at 127 */
    /* 0x12 */ short ramp_target; /* lower target for the decreasing secondary ramp */
    /* 0x14 */ short ramp_step; /* secondary ramp step per active update */
    /* 0x16 */ unsigned short fade_in_step; /* primary fade increase per active update */
    /* 0x18 */ unsigned short fade_out_step; /* primary fade decrease per active update */
} SoundTask;

#endif
