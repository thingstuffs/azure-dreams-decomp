#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"



/* Returns whether the indexed availability bit is set and its lock bit is clear. */
s16 test_sound_channel_availability(s16 bit_index) {
    SoundPlaybackState *flags = &sound_playback_state;
    if (!(flags->flags04 & (SOUND_BANK_LOAD_PENDING << bit_index))) {
        if (sound_playback_state.flags00 & (SOUND_BANK_LOADED << bit_index))
            return 1;
    }
    return 0;
}
