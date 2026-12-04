#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"

/*
 * Clears, activates, or deactivates a status effect according to the supplied code.
 *
 * Canonical status-block struct at sound_playback_state (see src/w_800552C8.c, src/w_80054C58.c,
 * etc.)
 *
 * Canonical "task/timer object" struct (see src/w_800552C8.c).
 */
void handle_sequence_control_code(u8 code) {
    switch (code) {
    case 0x71:
        if (sound_playback_state.flags00 & 0x1100) {
            sound_sequence_task.fade_level = 0;
            apply_scaled_sound_slot_volume();
            sound_reset_sequence_slot_to_idle(sound_playback_state.sequence_slot);
            sound_free_sequence_slot(sound_playback_state.sequence_slot);
        }
        sound_sequence_task.fade_mode = 0;
        sound_playback_state.flags00 &= ~0x100;
        sound_playback_state.flags00 &= ~0x1000;
        sound_playback_state.flags04 &= ~2;
        if (sound_playback_state.pending_selection != -1) {
            start_pending_selection();
        }
        break;
    case 0xE1:
        if (sound_playback_state.flags00 & 0x100) {
            suspend_sequence_slot(sound_playback_state.sequence_slot);
            sound_playback_state.flags00 = (sound_playback_state.flags00 & ~0x100) | 0x1000;
        }
        break;
    case 0xF1:
        if (sound_playback_state.flags00 & 0x1000) {
            activate_sequence_slot(sound_playback_state.sequence_slot);
            sound_playback_state.flags00 = (sound_playback_state.flags00 & ~0x1000) | 0x100;
        }
        break;
    }
}
