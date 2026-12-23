#include "engine/effect/cache_afe.h"

#include "engine/graphics.h"
#include "sdk/libetc.h"

/* Services queued sound when the time since the last VSync, in units of 256 lines and
 * cut to 8 or 9 bits, has changed; returns 2 when it has not. */
s32 service_sound_on_vsync_elapsed_change(s32 id_mode) {
    u16 cached_id;
    u16 new_id;
    u32 vsync_result;
    u32 id_bits;
    u32 new_id_bits;

    vsync_result = VSync(1);
    cached_id = cached_vsync_elapsed;
    id_bits = vsync_result >> 8;
    if (id_mode == 2 ? ((id_bits & 0x1FF) != cached_id) : ((id_bits & 0xFF) != cached_id)) {
        new_id_bits = vsync_result >> 8;
        if (id_mode == 2) {
            new_id = new_id_bits & 0x1FF;
        } else {
            new_id = new_id_bits & 0xFF;
        }
        cached_vsync_elapsed = new_id;
        return drain_audio_commands_and_service_channels();
    }
    return 2;
}
u16 cached_vsync_elapsed = 0;
