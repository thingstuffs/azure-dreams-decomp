#include "slus.h"
#include "common.h"
#include "engine/text.h"

/* Returns 1 when neither the sound sequence nor the CD stream is busy. */
s32 is_sound_mode_unblocked(void) {
    s32 sound_idle = 0;

    if (read_sound_mode_blocking_status(SOUND_KIND_SEQUENCE) == SOUND_STATUS_IDLE) {
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) == SOUND_STATUS_IDLE) {
            sound_idle = 1;
        }
    }
    return sound_idle;
}
