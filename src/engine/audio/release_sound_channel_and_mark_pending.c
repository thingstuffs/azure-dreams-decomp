#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "shared/audio_commands.h"
#include "engine/audio/data.h"

/* Stop a playing sequence for bank zero, release the selected bank and mark it for loading. */
void release_sound_channel_and_mark_pending(s16 bank_slot) {
    if (bank_slot == AUDIO_BANK_SEQUENCE && (sound_playback_state.playback_flags & SOUND_SEQUENCE_PLAYING)) {
        handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
    }
    release_enabled_sound_channel(bank_slot);
    sound_playback_state.pending_flags |= SOUND_BANK_LOAD_PENDING << bank_slot;
}
