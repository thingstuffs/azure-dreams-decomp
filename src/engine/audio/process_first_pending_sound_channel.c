#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"

/* Empty; no call or pointer to it was found. */
void func_80055CEC(void) {
}

/* Loads the first of the four sound banks marked as waiting in the top byte of pending_flags and clears its mark. */
void process_first_pending_sound_channel(void) {
    u32 bank_slot;
    u32 bank_load_bit;
    u32 pending_bit;
    u32 pending_flags = sound_playback_state.pending_flags & 0xFF000000;

    for (bank_slot = 0; bank_slot < 4; bank_slot++) {
        bank_load_bit = SOUND_BANK_LOAD_PENDING << bank_slot;
        pending_bit = bank_load_bit & 0xF000000;
        if (pending_flags & pending_bit) {
            sound_load_pending_bank_slot(bank_slot);
            sound_playback_state.pending_flags &= ~pending_bit;
            break;
        }
    }
}
