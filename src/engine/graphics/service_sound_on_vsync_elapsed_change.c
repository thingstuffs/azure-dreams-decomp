#include "engine/effect/cache_afe.h"

#include "engine/graphics.h"
#include "sdk/libetc.h"

/* Services queued sound when the time since the last VSync, in units of 256 lines and
 * cut to 8 or 9 bits, has changed; returns 2 when it has not and nothing defined when it has. */
s32 service_sound_on_vsync_elapsed_change(s32 mask_mode) {
    u16 previous_elapsed;
    u16 new_elapsed;
    u32 vsync_result;
    u32 elapsed;
    u32 elapsed_copy;

    vsync_result = VSync(VSYNC_QUERY_ELAPSED);
    previous_elapsed = cached_vsync_elapsed;
    elapsed = vsync_result >> 8;
    if (mask_mode == SOUND_VSYNC_WIDE_ID ? ((elapsed & 0x1FF) != previous_elapsed)
                                         : ((elapsed & 0xFF) != previous_elapsed)) {
        elapsed_copy = vsync_result >> 8;
        if (mask_mode == SOUND_VSYNC_WIDE_ID) {
            new_elapsed = elapsed_copy & 0x1FF;
        } else {
            new_elapsed = elapsed_copy & 0xFF;
        }
        cached_vsync_elapsed = new_elapsed;
        /* BUG: retail sets no result on this path; no caller reads one. */
        drain_audio_commands_and_service_channels();
    } else {
        return 2;
    }
}
u16 cached_vsync_elapsed = 0;
