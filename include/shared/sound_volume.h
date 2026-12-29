#ifndef SHARED_SOUND_VOLUME_H
#define SHARED_SOUND_VOLUME_H

/* reset_audio_status sets three Q15 scales in g_volume_scale to 0x7FFF. At boot and on option changes,
 * sound_set_voice_gain_scale, sound_set_sequence_volume_scale and sound_set_cd_playback_volume_scale store
 * saved_voice_gain_scale, saved_sequence_volume_scale and saved_cd_playback_volume_scale in [0], [1] and [2]
 * respectively. set_volume_scale_by_selector and get_volume_scale_by_selector use 2, 1 and 4 in that order. Each
 * uses level * g_volume_scale[i] / 32767. With [0], start_scaled_effect_voices calls
 * start_sound_effect_program_voices for the program's tones. If 2 * floor * g_volume_scale[0] / 32767 is nonzero,
 * it subtracts this share from the gain and calls again with that share for reverb. The floor is capped at 40 in
 * dungeons and zero elsewhere. With [1], apply_scaled_sound_slot_volume passes two 7-bit gains for
 * sound_playback_state.sequence_slot to set_sequence_slot_gains. With [2], apply_scaled_cd_stream_volume calls
 * set_spu_cd_or_ext_volume (mode 0, value * 256). Both use fade and ramp from sound_sequence_task and
 * sound_stream_task respectively. The [8] declaration keeps the array over 8 bytes for a matching build. Its true
 * size is unknown. */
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
    /* Set during muted stream setup and cleared when the CD driver signals that reading has started. */
    SOUND_STREAM_STARTING = 0x200,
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

/* SoundPlaybackState.pending_selection holds a packed request or the empty marker. */
enum SoundSelection {
    SOUND_SELECTION_NONE = -1, /* Leave no pending sequence to start */
};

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

/* The sequence SoundTask uses this default level and fade target. */
enum SequenceFadeLevel {
    SEQUENCE_DEFAULT_VOLUME = 0x64, /* Level after a reset, and when no bank header is at hand */
};

/* The CD stream task starts its fade at the level selected by the cue. */
enum StreamFadeLevel {
    STREAM_ATTENUATED_LEVEL = 0x5F, /* Use the reduced stream level for attenuation mode one */
};

/* Each g_volume_scale entry is a gain factor with the same unity divisor. */
enum VolumeScale {
    VOLUME_SCALE_UNITY = 0x7FFF, /* Preserve the input level when applying the saved volume scale */
};

#endif
