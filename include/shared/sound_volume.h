#ifndef SHARED_SOUND_VOLUME_H
#define SHARED_SOUND_VOLUME_H

/* g_volume_scale: three Q15 volume scale factors of the sound code. reset_audio_status sets all three to
 * 0x7FFF. sound_set_voice_gain_scale, sound_set_sequence_volume_scale and sound_set_cd_playback_volume_scale (and
 * set_volume_scale_by_selector with selector 2, 1 or 4) store the option words saved_voice_gain_scale,
 * saved_sequence_volume_scale and saved_cd_playback_volume_scale into [0], [1] and [2] at boot and when the options
 * change; get_volume_scale_by_selector reads them back by the same selector. Each is used as level * g_volume_scale[i]
 * / 32767. [0]: start_scaled_effect_voices, the gain it passes to start_sound_effect_program_voices (starts voices for
 * a program's tones); a second gain, from the audio meter and with twice [0], is taken off the first. [1]:
 * apply_scaled_sound_slot_volume, the level of sound_sequence_task, passed to set_sequence_slot_gains (two 7-bit values
 * for sound_playback_state.sequence_slot). [2]: apply_scaled_cd_stream_volume, the level of sound_stream_task, passed
 * to set_spu_cd_or_ext_volume (mode 0, value * 256). The size [8] is on purpose: it must be more than 8 bytes or the
 * program does not match. The true extent is not known. */
extern short g_volume_scale[8];

/* The kinds of sound: the argument of read_sound_mode_blocking_status and of the volume routines
 * set_volume_scale_by_selector and get_volume_scale_by_selector. The low bits of the stop, pause, resume and fade commands
 * (AudioCommand 0x70 to 0xFF) are the same numbers. */
enum SoundKind {
    SOUND_KIND_SEQUENCE = 1, /* the music that the sequence player makes */
    SOUND_KIND_EFFECTS = 2,  /* the voices of sound effects; read_sound_mode_blocking_status does not know them */
    SOUND_KIND_STREAM = 4    /* music and voices read from the disc */
};

/* What read_sound_mode_blocking_status says about one kind. */
enum SoundStatus {
    SOUND_STATUS_IDLE = 0,
    SOUND_STATUS_PLAYING = 1,
    SOUND_STATUS_PAUSED = 2,
    SOUND_STATUS_FADING_OUT = 3,
    SOUND_STATUS_STARTING = 0x100 /* only the stream: the disc has been asked for it, nothing is heard yet */
};

/* SoundPlaybackState.flags00. */
enum SoundPlaybackFlags {
    SOUND_STEREO = 0x10, /* set_cd_audio_mix_mode sets one of these two */
    SOUND_MONO = 0x20,
    SOUND_SEQUENCE_PLAYING = 0x100,
    SOUND_STREAM_PLAYING = 0x400,
    SOUND_SEQUENCE_PAUSED = 0x1000, /* handle_sequence_control_code exchanges it with SOUND_SEQUENCE_PLAYING */
    SOUND_STREAM_PAUSED = 0x4000,   /* paused_sector holds the place where the stream goes on, 0 when a new stream takes its place */
    SOUND_BANK_LOADED = 0x10000     /* of bank slot 0; the bit of slot n is SOUND_BANK_LOADED << n */
};

/* SoundPlaybackState.flags04. */
enum SoundPendingFlags {
    SOUND_SEQUENCE_WAITS_FOR_BANK = 0x2, /* start_pending_selection runs again until bank slot 0 is loaded */
    SOUND_STREAM_STARTING = 0x200,       /* from the seek to the first data of the stream */
    SOUND_BANK_LOAD_PENDING = 0x01000000 /* of bank slot 0; the bit of slot n is SOUND_BANK_LOAD_PENDING << n */
};

/* The CD request and activation routines move the pending words +0x10 and +0x14 into +0x08 and +0x0C and test or set
 * the two leading flag words. The XA file and channel bytes are copied unchanged. Extent 0x34 is the observed
 * layout, not a boundary. */
/* Resident sound playback request/status block.
 * reset_audio_status clears flags and request words before playback service resumes. */
typedef struct SoundPlaybackState {
    /* 0x00 */ unsigned int flags00; /* enum SoundPlaybackFlags; reset_audio_status leaves SOUND_STEREO alone set */
    /* 0x04 */ unsigned int flags04; /* enum SoundPendingFlags; reset_audio_status clears it */
    /* 0x08 */ unsigned int stream_start_sector;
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
    /* 0x30 */ unsigned char stream_xa_channel;
    /* 0x31 */ unsigned char pending_xa_channel;
    /* 0x32 */ unsigned char stream_xa_file;
    /* 0x33 */ unsigned char pending_xa_file;
} SoundPlaybackState;

/* Both D_80084858 and D_800848F8 are passed to the same initializer. Their
 * +00 callback is installed by sound init, then called by the update routine.
 * +08 is scaled by volumeScale before playback; its other role differs by
 * instance, so no universal volume/note name is asserted. */
/* Audio parameter update called with no arguments and no return value.
 * Active fade/ramp updates invoke it after changing the task values, except on the last step of a fade-out. */
typedef void (*sound_task_callback_fn)(void);

/* Callbacks of the SoundTask records, which apply the volume after a step of a fade or ramp; both take no arguments. */
#include "engine/audio/slots.h"
void apply_scaled_cd_stream_volume(void);

/* SoundTask.fade_mode and ramp_mode. */
enum SoundFadeMode {
    SOUND_FADE_NONE = 0,
    SOUND_FADE_UP = 1,   /* a step up at each update */
    SOUND_FADE_DOWN = 2, /* a step down at each update */
    SOUND_FADE_DONE = 3  /* no further step to take, also just after a reset */
};

/* Audio fade and parameter-ramp state for the sequence and CD stream tasks.
 * reset_audio_status calls initialize_audio_ramp_defaults, installs callbacks and sets task-specific limits. */
typedef struct SoundTask {
    /* 0x00 */ sound_task_callback_fn callback; /* applies changed audio values; called after each step of a fade or ramp, except the last step of a fade-out */
    /* 0x04 */ int fade_mode; /* primary fade: enum SoundFadeMode */
    /* 0x08 */ short fade_level; /* current primary fade value */
    /* 0x0A */ short fade_target; /* upper target for the increasing primary fade */
    /* 0x0C */ int ramp_mode; /* secondary ramp: enum SoundFadeMode */
    /* 0x10 */ short ramp_level; /* current secondary ramp value; increasing updates clamp it at 127 */
    /* 0x12 */ short ramp_target; /* lower target for the decreasing secondary ramp */
    /* 0x14 */ short ramp_step; /* secondary ramp step per active update */
    /* 0x16 */ unsigned short fade_in_step; /* primary fade increase per active update */
    /* 0x18 */ unsigned short fade_out_step; /* primary fade decrease per active update */
} SoundTask;

#endif
