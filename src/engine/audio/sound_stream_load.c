/* Double-buffered sound stream selection and loading of sound-set resources from CD. */
#include "engine/audio/sound_set_resources.h"
#include "common.h"
#include "engine/audio/data.h"
#include "engine/cd.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/cd_commands.h"
#include "engine/audio.h"
#include "slus/cue_parameters_data.h"

s8 loaded_sound_set_index = -1;

static s16 sound_stream_buffer_index;
/* Store the four CD cue parameters and request playback through the audio queue. */
void set_cd_cue_and_submit_sound_command(int attenuation_mode, int base_sector, int channel_and_from, int file_and_to) {
    sound_set_cd_cue_parameters(attenuation_mode, base_sector, channel_and_from, file_and_to);
    SD_Call(AUDIO_PLAY_CD_CUE);
}

/* Switches to a buffered sound entry, reading it and the mode's sound set from disc as needed. Returns 1 if it is
 * already current. */
s32 load_sound_stream_and_sound_set(s16 entry_index, s16 sound_set_index) {
    if (sound_stream_resource_entries[entry_index] == sound_stream_buffer_entries[sound_stream_buffer_index]) {
        return SOUND_STREAM_CURRENT;
    }

    sound_stream_buffer_index ^= 1;

    if (sound_stream_resource_entries[entry_index] != sound_stream_buffer_entries[sound_stream_buffer_index]) {
        drain_audio_commands_and_service_channels();

        if (loaded_sound_set_index != sound_set_index) {
            fade_sequence_and_wait_until_idle();
        }

        sound_stream_resource_entries[entry_index]->sectors_and_destination &= ~CD_READ_ADDRESS_MASK;
        sound_stream_resource_entries[entry_index]->sectors_and_destination |=
            ((sound_stream_buffer_index != 0) ? (s32)&sound_stream_secondary_marker_address
                                              : (s32)&sound_stream_primary_marker_address) &
            CD_READ_ADDRESS_MASK;

        Control_CD(CdlReadN, sound_stream_resource_entries[entry_index], NULL);
        sound_stream_buffer_entries[sound_stream_buffer_index] = sound_stream_resource_entries[entry_index];
        drain_cd_command_queue();
    }

    load_sound_set(sound_set_index);

    SD_Call((sound_stream_buffer_index != 0) ? AUDIO_SELECT_SECONDARY_MARKERS : AUDIO_SELECT_PRIMARY_MARKERS);

    return SOUND_STREAM_PROCESSED;
}

/* Loads a changed sound set and its payload from CD, submits it to the driver and waits for readiness. */
s32 load_sound_set(s16 sound_set_index) {
    if (loaded_sound_set_index != sound_set_index) {
        SoundSetResourceEntry *sound_sets = sound_set_resources;
        SoundSetResourceEntry *sound_set = sound_sets + sound_set_index;

        Control_CD(CdlReadN, sound_set->first_cd_command, NULL);
        DrawSync(GPU_SYNC_WAIT);
        gpu_scratch_write_pointer = gpu_scratch_buffer_base;
        Control_CD(CdlReadN, sound_set->second_cd_command, NULL);
        loaded_sound_set_index = sound_set_index;
        drain_cd_command_queue();
        set_sound_payload_slot(gpu_scratch_buffer_base);
        SD_Call(AUDIO_LOAD_BANK_0);
        drain_audio_commands_and_service_channels();
        while (is_sound_bank_loaded(AUDIO_BANK_SEQUENCE) != 1) {
        }
        return 0;
    }
    return 1;
}

/* Return the disc sector where playing the CD cue that is set starts, 32 before the first sector of its sound;
 * callers seek there in advance. */
int get_stream_cue_seek_sector(void) {
    CdCueParameters *cue = read_sound_stream_cue_pointer();
    int sector_offset = cue->channel_and_start & CD_CUE_SECTOR_MASK;
    sector_offset -= 0x20;
    return sector_offset + cue->base_sector;
}
