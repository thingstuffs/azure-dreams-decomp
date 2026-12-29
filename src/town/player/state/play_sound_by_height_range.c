#include "common.h"
#include "slus.h"
#include "town/player/state.h"
#include "town/player/overlay_height_data.h"


/* Plays sound 0x518 or AUDIO_JUMP according to the global flag. */
void play_sound_by_height_range(void) {
    if (overlay_height_in_range != 0) {
        SD_Call(AUDIO_LAUNCH);
        return;
    }
    SD_Call(AUDIO_JUMP);
}
