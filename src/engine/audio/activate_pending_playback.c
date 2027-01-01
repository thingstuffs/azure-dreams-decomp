#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"

/* Makes the pending stream range and XA channel current, ends any stream ramp at level 128 and clears the stream's
 * playing, paused and starting flags. */
void activate_pending_playback(void) {
    SoundPlaybackState *playback = &sound_playback_state;
    u32 start_sector = playback->pending_start_sector;
    u32 end_sector = playback->pending_end_sector;
    u8 xa_channel = playback->pending_xa_channel;
    u8 xa_file = playback->pending_xa_file;

    playback->pending_start_sector = 0;
    playback->pending_end_sector = 0;
    playback->pending_xa_channel = 0;
    playback->pending_xa_file = 0;

    sound_stream_task.ramp_mode = SOUND_FADE_DONE;
    sound_stream_task.ramp_level = 0x80;

    playback->stream_start_sector = start_sector;
    playback->stream_end_sector = end_sector;
    playback->stream_xa_channel = xa_channel;
    playback->stream_xa_file = xa_file;

    playback->playback_flags &= ~SOUND_STREAM_PLAYING;
    playback->playback_flags &= ~SOUND_STREAM_PAUSED;
    playback->pending_flags &= ~SOUND_STREAM_STARTING;
}
