#include "shared/sound_state.h"
#include "common.h"
#include "slus.h"
#include "slus/data.h"

/*
 * Returns the blocking status for the selected mode from flags and pending state.
 * The status block is declared larger than 8 bytes on purpose; without that the access does not match.
 */
s32 read_sound_mode_blocking_status(s32 mode) {
    s32 flags;

    switch (mode) {
    case 1:
        flags = sound_playback_state.flags00;
        if (flags & 0x1000) {
            return 2;
        }
        if (audio_sequence_task_phase == 2) {
            return 3;
        }
        if (flags & 0x100) {
            return 1;
        }
        return 0;
    case 4:
        if (sound_playback_state.flags04 & 0x200) {
            return 0x100;
        }
        flags = sound_playback_state.flags00;
        if (flags & 0x4000) {
            return 2;
        }
        if (sound_mode_four_pending_state == 2) {
            return 3;
        }
        if (flags & 0x400) {
            return 1;
        }
        return 0;
    default:
        return -1;
    }
}
