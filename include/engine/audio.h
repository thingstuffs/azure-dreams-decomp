#ifndef ENGINE_AUDIO_H
#define ENGINE_AUDIO_H
/* Audio playback, stream control and speaker resource lookup. */

#include "engine/audio/slots.h"
#include "common.h"
#include "shared/sound_volume.h"
#include "shared/resident_resources.h"
#include "engine/audio/commands.h"

struct Controller;
struct ObjectNodeHeader;
struct SoundTask;

/* A file of the disc that holds the sequences of one sound stream entry; sound_stream_primary_marker_address and
 * sound_stream_secondary_marker_address each take one. The game reads the count alone. The other members are as in all 44
 * files that sound_stream_resource_entries lists. */
typedef struct AudioSelectionBlock {
    u32 file_tag; /* "KCET" */
    u32 file_size; /* bytes that follow this word */
    u32 records_tag; /* "TSDB" */
    u32 records_size; /* bytes of all records, their heads included */
    s32 count; /* 1 or 2 in the files; the table of their addresses has room for 16 */
    u8 records[0]; /* AudioSelectionRecord, each with a payload of its own size */
} AudioSelectionBlock;

/* activate_pending_playback.c */
void activate_pending_playback(void);

/* audio_dispatch_stream_request.c */
void audio_dispatch_stream_request(s32 message);

/* drain_audio_commands_and_service_channels.c */
void drain_audio_commands_and_service_channels(void);

/* audio_handle_stream_control_event.c */
void audio_handle_stream_control_event(s32 event);

/* update_cd_stream_ramp_and_completion.c */
void update_cd_stream_ramp_and_completion(void);

/* audio_load_sound_effect_bank.c */
void audio_load_sound_effect_bank(s16 record_id);

/* build_record_pointer_table.c */
void build_record_pointer_table(AudioSelectionBlock *block, u32 table_index);

/* check_cd_stream_end.c */
void check_cd_stream_end(void);

/* effect_voice_commands.c */
void start_or_stop_effect_voices(s32 selector);

/* dispatch_audio_event.c */
void dispatch_audio_event(s32 event);

/* key_off_all_voices.c */
void key_off_all_voices(s16 unused);

/* release_sound_channel_and_mark_pending.c */
void release_sound_channel_and_mark_pending(s16 bank_slot);

/* stop_effect_voices_of_loaded_banks.c */
void stop_effect_voices_of_loaded_banks(void);

/* Alias at sound_sequence_task +0x0C. The separate symbol and twelve-byte
 * declaration preserve absolute addressing. Only ramp_mode is used here. */
typedef struct SequenceRampMode {
    s32 ramp_mode;
    u8 pad_04[8];
} SequenceRampMode;

extern SequenceRampMode audio_sequence_task_mode;

/* resource_directory.c */
SpeakerSoundEntry *find_speaker_resource_state(s32 speaker_id);

/* get_volume_scale_by_selector.c */
s32 get_volume_scale_by_selector(s32 selector);

/* handle_sequence_control_code.c */
void handle_sequence_control_code(u8 code);

/* init_audio_staging_buffers.c */
void init_audio_staging_buffers(void);

/* init_audio_subsystem.c */
void init_audio_subsystem(void);

/* dispatch_sound_word_unless_disabled.c */
short dispatch_sound_word_unless_disabled(int sound_command);

/* process_first_pending_sound_channel.c */
void process_first_pending_sound_channel(void);

/* get_capped_dungeon_floor.c */
s32 get_capped_dungeon_floor(void);

/* release_enabled_sound_channel.c */
void release_enabled_sound_channel(s16 bank_slot);

/* reset_cd_stream_positions_and_mix.c */
void reset_cd_stream_positions_and_mix(void);

/* reset_audio_status.c */
void reset_audio_status(void);

/* init_shaded_line_effect_sequence.c */
void init_shaded_line_effect_sequence(struct ObjectNodeHeader *node, struct Controller *owner);

/* select_marker_table.c */
void select_marker_table(u16 marker_code);

/* service_audio_channels.c */
void service_audio_channels(void);

/* service_audio_events.c */
void service_audio_events(void);

/* sequence_timer_control.c */
void enable_audio_timer_updates(void);

/* set_cd_audio_mix_mode.c */
void set_cd_audio_mix_mode(s32 mix_mode);

/* begin_sound_task_fade_out.c */
void begin_sound_task_fade_out(s32 fade_command, SoundTask *task);

/* set_volume_scale_by_selector.c */
void set_volume_scale_by_selector(s16 scale, s32 sound_kind);

/* sound_assign_bank_payload.c */
void sound_assign_bank_payload(s32 selector);

/* sound_begin_cd_playback_setup.c */
void sound_begin_cd_playback_setup(void);

/* sound_check_or_wait_for_spu_transfer.c */
s16 sound_check_or_wait_for_spu_transfer(s16 wait_for_completion);

/* sound_get_cd_sector_position.c */
int sound_get_cd_sector_position(void);

/* sound_set_sequence_volume_scale.c */
void sound_set_sequence_volume_scale(s16 scale);

/* sound_set_spu_master_volume.c */
void sound_set_spu_master_volume(s32 left_volume, s32 right_volume);

/* start_scaled_effect_voices.c */
void start_scaled_effect_voices(s32 bank_program, s32 note_pitch);

/* sound_stream_load.c */
s32 load_sound_stream_and_sound_set(s16 entry_index, s16 sound_set_index);
s32 func_8004450C(s16 state_index);
s32 load_sound_set(s16 sound_set_index);

/* start_pending_selection.c */
void start_pending_selection(void);

/* shut_down_audio.c */
void shut_down_audio(void);

/* set_spu_cd_or_ext_volume.c */
void set_spu_cd_or_ext_volume(s32 external_input, s16 left_volume, s16 right_volume);

/* set_cd_ext_reverb_or_mix.c */
void set_cd_ext_reverb_or_mix(u8 external_input, u8 use_reverb, u8 enabled);

/* is_sound_bank_loaded.c */
s16 is_sound_bank_loaded(s16 bit_index);

/* update_audio_fade.c */
s32 update_audio_fade(struct SoundTask *task);

/* update_audio_ramp.c */
void update_audio_ramp(struct SoundTask *ramp);

/* start_cd_stream_and_mix_when_ready.c */
void start_cd_stream_and_mix_when_ready(void);

/* fade_sequence_and_wait_until_idle.c */
void fade_sequence_and_wait_until_idle(void);

/* Data declarations. */
extern s8 loaded_sound_set_index;

/* Sound set selected by the mode argument of load_sound_stream_and_sound_set. */
enum SoundSetIndex {
    SOUND_SET_TOWN = 0, /* Load the sound resources used by town and scene transitions */
    SOUND_SET_DUNGEON = 1, /* Select the dungeon sound resources when changing the stream */
};

/* Both sound stream loaders report whether the requested stream was already current. */
enum SoundStreamResult {
    /* The loader processed the alternate buffer, which may already hold the requested stream */
    SOUND_STREAM_PROCESSED = 0,
    SOUND_STREAM_CURRENT = 1, /* The requested stream is already current, so leave the buffers alone */
};

/* The low byte of an effect selector supplies the program and note indices. */
enum EffectSelectorField {
    EFFECT_PROGRAM_SHIFT = 4, /* Use the upper nibble of the selector byte as the program index */
    EFFECT_NOTE_INDEX_MASK = 0xF, /* Use the low nibble to choose a pitch within the program */
};

/* Bank zero offsets the program number when selecting sound effects. */
enum SequenceBankProgram {
    SEQUENCE_BANK_EFFECT_BASE = 0x10, /* Skip the sequence programs when addressing an effect in bank zero */
};

/* The first argument selects the SPU input for volume, mixing and reverb. */
enum AudioInput {
    AUDIO_INPUT_CD = 0, /* Set the volume or mixing controls for the CD input */
    AUDIO_INPUT_EXTERNAL = 1, /* Any nonzero selector controls the external input */
};

#endif
