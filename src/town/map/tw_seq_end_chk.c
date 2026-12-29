#include "common.h"
#include "slus.h"
#include "town/map.h"

/* tw_seq_end_chk: return 1 if the sequence sound is idle (not playing, paused or fading out), else 0. */
s32 tw_seq_end_chk(void) {
    return read_sound_mode_blocking_status(SOUND_KIND_SEQUENCE) == SOUND_STATUS_IDLE;
}
