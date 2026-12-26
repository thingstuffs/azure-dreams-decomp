#include "shared/sound_volume.h"
#include "slus/owned_80044698.h"

#include "engine/audio.h"
#include "engine/graphics.h"
#include "sdk/libetc.h"
#include "slus.h"

/* Waits for sound mode 1 to become idle, issuing command 0xC1 if needed and servicing sound each field. */
void wait_until_sound_idle(void)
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

        service_sound_on_vsync_elapsed_change(2);

        frame_value = (u32)VSync(1) >> 8 & 0x1FF;
        if ((u32)frame_value != sound_idle_vsync_elapsed) {
            sound_idle_vsync_elapsed = frame_value;
        }
    }
}
u16 sound_idle_vsync_elapsed = 0;
