#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/cd_commands.h"

/* Handles byte opcodes to arm, commit, or cancel a countdown. */
void audio_handle_stream_control_event(s32 event) {
    s32 opcode = event & 0xFF;

    switch (opcode) {
    case 0x74:
        set_cd_ext_reverb_or_mix(0, 0, 0);
        Control_CD(CdlPause, 0, 0);
        sound_playback_state.flags00 &= ~0x400;
        if (sound_playback_state.paused_sector == 0) {
            audio_sequence_task_mode.ramp_mode = 1;
            sound_stream_task.fade_mode = 0;
            if (sound_playback_state.pending_start_sector != 0) {
                s16 countdown = select_audio_mode_attenuation(sound_playback_state.stream_attenuation_mode);
                sound_stream_task.fade_level = countdown;
                sound_stream_task.fade_target = countdown;
                break;
            }
        }
        return;

    case 0xE4:
        if (sound_playback_state.flags04 & 0x200) {
            Control_CD(CdlPause, 0, 0);
            return;
        }
        if (sound_playback_state.flags00 & 0x400) {
            u32 cd_position = sound_get_cd_sector_position();
            sound_playback_state.paused_sector = cd_position;
            if (sound_playback_state.stream_start_sector >= cd_position) {
                sound_playback_state.paused_sector = sound_playback_state.stream_start_sector;
            }
            sound_stream_task_word[0] = 2;
            sound_playback_state.pending_start_sector = sound_playback_state.paused_sector;
            sound_playback_state.pending_end_sector = sound_playback_state.stream_end_sector;
            sound_playback_state.pending_xa_channel = sound_playback_state.stream_xa_channel;
            sound_playback_state.pending_xa_file = sound_playback_state.stream_xa_file;
            sound_playback_state.flags00 |= 0x4000;
        }
        return;

    case 0xF4:
        if (sound_playback_state.flags00 & 0x4000) {
            sound_playback_state.paused_sector = 0;
            break;
        }
        return;

    default:
        return;
    }
    activate_pending_playback();
    sound_begin_cd_playback_setup();
}
