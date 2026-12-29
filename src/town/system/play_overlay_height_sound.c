#include "common.h"
#include "town/system.h"
#include "slus.h"
#include "town/player/overlay_height_data.h"


/* Play AUDIO_SPLASH if overlay_height_in_range is set, else sound 0x508. */
void play_overlay_height_sound(void) {
    if (overlay_height_in_range != 0) {
        SD_Call(AUDIO_SPLASH);
        return;
    }
    SD_Call(AUDIO_LANDING);
}
