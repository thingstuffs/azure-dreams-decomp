#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/cd_commands.h"

/* Stop, pause or resume the CD stream. Pausing during playback saves a restart sector. During startup it only
 * queues a CD pause. */
void audio_handle_stream_control_event(s32 event) {
    s32 opcode = event & 0xFF;

    switch (opcode) {
    case AUDIO_STOP_CD:
        set_cd_ext_reverb_or_mix(AUDIO_INPUT_CD, 0, 0);
        Control_CD(CdlPause, NULL, NULL);
        sound_playback_state.playback_flags &= ~SOUND_STREAM_PLAYING;
        if (sound_playback_state.paused_sector == 0) {
            audio_sequence_task_mode.ramp_mode = SOUND_FADE_UP;
            sound_stream_task.fade_mode = SOUND_FADE_NONE;
            if (sound_playback_state.pending_start_sector != 0) {
                s16 fade_level = select_audio_mode_attenuation(sound_playback_state.stream_attenuation_mode);
                sound_stream_task.fade_level = fade_level;
                sound_stream_task.fade_target = fade_level;
                break;
            }
        }
        return;

    case AUDIO_PAUSE_STREAM:
        if (sound_playback_state.pending_flags & SOUND_STREAM_STARTING) {
            Control_CD(CdlPause, NULL, NULL);
            return;
        }
        if (sound_playback_state.playback_flags & SOUND_STREAM_PLAYING) {
            u32 cd_position = sound_get_cd_sector_position();
            sound_playback_state.paused_sector = cd_position;
            if (sound_playback_state.stream_start_sector >= cd_position) {
                sound_playback_state.paused_sector = sound_playback_state.stream_start_sector;
            }
            sound_stream_ramp_mode[0] = SOUND_FADE_DOWN;
            sound_playback_state.pending_start_sector = sound_playback_state.paused_sector;
            sound_playback_state.pending_end_sector = sound_playback_state.stream_end_sector;
            sound_playback_state.pending_xa_channel = sound_playback_state.stream_xa_channel;
            sound_playback_state.pending_xa_file = sound_playback_state.stream_xa_file;
            sound_playback_state.playback_flags |= SOUND_STREAM_PAUSED;
        }
        return;

    case AUDIO_RESUME_STREAM:
        if (sound_playback_state.playback_flags & SOUND_STREAM_PAUSED) {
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
