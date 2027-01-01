#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"

/* Return 1 only if the indexed sound bank is marked loaded and has no load pending. */
s16 is_sound_bank_loaded(s16 bit_index) {
    SoundPlaybackState *playback = &sound_playback_state;
    if (!(playback->pending_flags & (SOUND_BANK_LOAD_PENDING << bit_index))) {
        if (sound_playback_state.playback_flags & (SOUND_BANK_LOADED << bit_index))
            return 1;
    }
    return 0;
}
