#include "slus.h"
#include "common.h"
#include "engine/text.h"

/* Returns 1 when pad key states 1 and 4 are both zero. */
s32 is_sound_mode_unblocked(void) {
    s32 keys_clear = 0;

    if (read_sound_mode_blocking_status(SOUND_KIND_SEQUENCE) == SOUND_STATUS_IDLE) {
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) == SOUND_STATUS_IDLE) {
            keys_clear = 1;
        }
    }
    return keys_clear;
}
