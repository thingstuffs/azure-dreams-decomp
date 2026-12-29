#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"

enum { CD_CUE_SECTOR_MASK = 0xFFFFFF };

/* Return 0x5F for mode one and 0x7F otherwise. */
int select_audio_mode_attenuation(int mode)
{
    if (mode == 1) {
        return 0x5F;
    }
    return 0x7F;
}

/* Starts the CD stream of the current cue, or stops, pauses or resumes the stream, as the message's type asks. */
void audio_dispatch_stream_request(s32 message)
{
    s32 message_type = message & 0xF000;
    switch (message_type) {
    case 0:
    {
        s16 signed_mode;
        int fade_level;
        SoundPlaybackState *status;
        u16 attenuation_mode;
        s32 *cue; /* the four words of sound_set_cd_cue_parameters */
        u32 offset_base;
        u32 flags;
        cue = read_sound_stream_cue_pointer();
        attenuation_mode = cue[0];
        status = &sound_playback_state;
        status->stream_attenuation_mode = attenuation_mode;
        offset_base = cue[1];
        status->pending_start_sector = cue[2];
        status->pending_end_sector = cue[3];
        status->pending_xa_channel = status->pending_start_sector >> 24;
        status->pending_xa_file = status->pending_end_sector >> 24;
        status->pending_start_sector &= CD_CUE_SECTOR_MASK;
        status->pending_end_sector &= CD_CUE_SECTOR_MASK;
        status->pending_start_sector -= 0x20;
        status->pending_start_sector += offset_base;
        status->pending_end_sector += 0x20;
        status->pending_end_sector += offset_base;
        status->paused_sector = 0;
        flags = status->flags00;
        if (flags & SOUND_STREAM_PLAYING) {
            status->flags00 = flags | SOUND_STREAM_PAUSED;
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

    case 0x1000:
        audio_handle_stream_control_event(AUDIO_STOP_CD);
        break;

    case 0x2000:
        audio_handle_stream_control_event(AUDIO_PAUSE_STREAM);
        break;

    case 0x4000:
        audio_handle_stream_control_event(AUDIO_RESUME_STREAM);
        break;

    }

}
