/* Double-buffered sound stream selection and loading of sound-set resources from CD. */
#include "slus/gp_af3_pair.h"
#include "common.h"
#include "engine/audio/data.h"
#include "engine/cd.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/cd_commands.h"
#include "engine/audio.h"

s8 loaded_sound_set_index = -1;

static s16 sound_stream_buffer_index;
/* Set the CD cue parameters from the four values and play the cue. */
void set_cd_cue_and_submit_sound_command(int first, int second, int third, int fourth)
{
    sound_set_cd_cue_parameters(first, second, third, fourth);
    SD_Call(AUDIO_PLAY_CD_CUE);
}

/* Switches to a buffered sound entry, reading it and the mode's sound set from disc as needed. Returns 1 if it is
 * already current. */
s32 load_sound_stream_and_sound_set(s16 entry_index, s16 mode)
{
    if (sound_stream_resource_entries[entry_index] == sound_stream_buffer_entries[sound_stream_buffer_index]) {
        return 1;
    }

    sound_stream_buffer_index ^= 1;

    if (sound_stream_resource_entries[entry_index] != sound_stream_buffer_entries[sound_stream_buffer_index]) {
        drain_audio_commands_and_service_channels();

        if (loaded_sound_set_index != mode) {
            fade_sequence_and_wait_until_idle();
        }

        sound_stream_resource_entries[entry_index]->sectors_and_destination &= ~0x7FFFFF;
        sound_stream_resource_entries[entry_index]->sectors_and_destination |=
            ((sound_stream_buffer_index != 0) ? (s32) sound_stream_secondary_marker_address : (s32) sound_stream_primary_marker_address) & 0x7FFFFF;

        Control_CD(CdlReadN, sound_stream_resource_entries[entry_index], 0);
        sound_stream_buffer_entries[sound_stream_buffer_index] = sound_stream_resource_entries[entry_index];
        drain_cd_command_queue();
    }

    load_sound_set(mode);

    SD_Call((sound_stream_buffer_index != 0) ? 0x22 : 0x21);

    return 0;
}

/* Loads a changed sound set and its payload from CD, submits it to the driver and waits for readiness. */
s32 load_sound_set(s16 state_index)
{
    if (loaded_sound_set_index != state_index) {
        SoundSetResourceEntry *state_table = sound_set_resources;
        SoundSetResourceEntry *state_entry = state_table + state_index;

        Control_CD(CdlReadN, state_entry->field4, 0);
        DrawSync(0);
        gpu_scratch_write_pointer = gpu_scratch_buffer_base;
        Control_CD(CdlReadN, state_entry->field0, 0);
        loaded_sound_set_index = state_index;
        drain_cd_command_queue();
        set_sound_payload_slot(gpu_scratch_buffer_base);
        SD_Call(0x11);
        drain_audio_commands_and_service_channels();
        while (is_sound_bank_loaded(0) != 1) {
        }
        return 0;
    }
    return 1;
}

/* Return the disc sector where playing the CD cue that is set starts, 32 before the first sector of its sound;
 * callers seek there in advance. */
int get_stream_cue_seek_sector(void)
{
    int *status = read_sound_stream_cue_pointer();
    int ticks = status[2] & 0xFFFFFF;
    ticks -= 0x20;
    return ticks + status[1];
}
