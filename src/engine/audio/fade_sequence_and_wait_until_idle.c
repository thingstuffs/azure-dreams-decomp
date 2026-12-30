#include "shared/sound_volume.h"
#include "engine/audio/fade_sequence_and_wait_until_idle.h"

#include "engine/audio.h"
#include "engine/graphics.h"
#include "sdk/libetc.h"
#include "slus.h"

/* Waits until the sequence is silent, asking it to fade out first and servicing sound while it waits. */
void fade_sequence_and_wait_until_idle(void)
{
    s32 first_poll_done = 0;
    s32 poll_state;
    s32 frame_value;

    for (;;) {
        poll_state = read_sound_mode_blocking_status(SOUND_KIND_SEQUENCE);
        if (poll_state == SOUND_STATUS_IDLE) {
            return;
        }

        frame_value = first_poll_done;
        if (frame_value == 0) {
            first_poll_done = 1;
            if (poll_state != SOUND_STATUS_FADING_OUT) {
                SD_Call(AUDIO_FADE_SEQUENCE);
            }
        }

        service_sound_on_vsync_elapsed_change(SOUND_VSYNC_WIDE_ID);

        frame_value = (u32)VSync(VSYNC_QUERY_ELAPSED) >> 8 & 0x1FF;
        if ((u32)frame_value != sound_idle_last_vsync_sample) {
            sound_idle_last_vsync_sample = frame_value;
        }
    }
}
u16 sound_idle_last_vsync_sample = 0;
