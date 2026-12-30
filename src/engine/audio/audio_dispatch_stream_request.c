#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/audio/sequence.h"
#include "slus/cue_parameters_data.h"

enum { CD_CUE_SECTOR_MASK = 0xFFFFFF };

/* Return 0x5F for mode one and 0x7F otherwise. */
int select_audio_mode_attenuation(int mode)
{
    if (mode == CD_CUE_REDUCED_LEVEL) {
        return STREAM_ATTENUATED_LEVEL;
    }
    return AUDIO_LEVEL_MAX;
}

/* Starts the CD stream of the current cue, or stops, pauses or resumes the stream, as the message's type asks. */
void audio_dispatch_stream_request(s32 message)
{
    s32 message_type = message & AUDIO_OPERATION_MASK;
    switch (message_type) {
    case AUDIO_OP_PLAY:
    {
        s16 signed_mode;
        int fade_level;
        SoundPlaybackState *status;
        u16 attenuation_mode;
        s32 *cue; /* the four words of sound_set_cd_cue_parameters */
        u32 offset_base;
        u32 playback_flags;
        cue = read_sound_stream_cue_pointer();
        attenuation_mode = cue[CD_CUE_ATTENUATION];
        status = &sound_playback_state;
        status->stream_attenuation_mode = attenuation_mode;
        offset_base = cue[CD_CUE_BASE_SECTOR];
        status->pending_start_sector = cue[CD_CUE_CHANNEL_AND_START];
        status->pending_end_sector = cue[CD_CUE_FILE_AND_END];
        status->pending_xa_channel = status->pending_start_sector >> 24;
        status->pending_xa_file = status->pending_end_sector >> 24;
        status->pending_start_sector &= CD_CUE_SECTOR_MASK;
        status->pending_end_sector &= CD_CUE_SECTOR_MASK;
        status->pending_start_sector -= 0x20;
        status->pending_start_sector += offset_base;
        status->pending_end_sector += 0x20;
        status->pending_end_sector += offset_base;
        status->paused_sector = 0;
        playback_flags = status->flags00;
        if (playback_flags & SOUND_STREAM_PLAYING) {
            status->flags00 = playback_flags | SOUND_STREAM_PAUSED;
            sound_stream_ramp_mode[0] = SOUND_FADE_DOWN;
            break;
        }
        if (status->flags04 & SOUND_STREAM_STARTING) {
            break;
        }
        sound_stream_task.fade_mode = SOUND_FADE_NONE;
        signed_mode = attenuation_mode;
        fade_level = select_audio_mode_attenuation(signed_mode);
        sound_stream_task.fade_level = fade_level;
        sound_stream_task.fade_target = fade_level;
        activate_pending_playback();
        sound_begin_cd_playback_setup();
        break;
    }

    case AUDIO_OP_STOP:
        audio_handle_stream_control_event(AUDIO_STOP_CD);
        break;

    case AUDIO_OP_PAUSE:
        audio_handle_stream_control_event(AUDIO_PAUSE_STREAM);
        break;

    case AUDIO_OP_RESUME:
        audio_handle_stream_control_event(AUDIO_RESUME_STREAM);
        break;

    }

}
