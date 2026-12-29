#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio/data.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/audio/slots.h"

enum { VAB_HEADER_BYTES = 32 };

/* Sets the playback state's pending selection to -1 and returns -1. */
int cancel_pending_sound_selection(void) {
    short *pending_selection = &sound_playback_state.pending_selection;
    int disabled;
    disabled = -1;
    *pending_selection = disabled;
    return disabled;
}

/* Starts playback of the pending selection when available and initializes its mode. */
void start_pending_selection(void)
{
    u8 bank_header[VAB_HEADER_BYTES];
    s16 volume_offset;
    u16 selection;
    s16 entry_index;
    s16 reverb_depth;
    u16 mode_bits;
    s16 is_ready;

    if (sound_playback_state.pending_selection == -1) {
        handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
        return;
    }
    is_ready = is_sound_bank_loaded(0);
    if (!is_ready) {
        sound_playback_state.flags04 |= SOUND_SEQUENCE_WAITS_FOR_BANK;
        return;
    }
    volume_offset = -(((u8)sound_playback_state.pending_selection >> 4) << 1);
    if (copy_sound_slot_info(0, bank_header) == 0) {
        set_sequence_volume_and_target(bank_header[0x18] + volume_offset);
    } else {
        set_sequence_volume_and_target(0x64);
    }

    selection = sound_playback_state.pending_selection;
    mode_bits = selection & 0xF000;
    entry_index = selection & 0xF;
    sound_playback_state.pending_selection = entry_index;
    reverb_depth = selection_reverb_depths[sound_playback_state.bank_index][entry_index];
    if (reverb_depth != 0) {
        set_reverb_depth(reverb_depth, reverb_depth);
    }
    sound_playback_state.sequence_slot = claim_free_sequence_slot(
        audio_selection_record_pointers[sound_playback_state.bank_index][sound_playback_state.pending_selection], 0);
    sound_playback_state.pending_selection = -1;
    sound_playback_state.flags00 &= ~SOUND_SEQUENCE_PAUSED;
    sound_playback_state.flags04 &= ~SOUND_SEQUENCE_WAITS_FOR_BANK;
    if (mode_bits != 0) {
        sound_sequence_task.fade_mode = SOUND_FADE_UP;
        sound_sequence_task.fade_level = 0;
        switch (mode_bits) {
        case 0x9000:
            sound_sequence_task.fade_in_step = 4;
            break;
        case 0x8000:
            sound_sequence_task.fade_in_step = 2;
            break;
        default:
            sound_sequence_task.fade_in_step = 0xA;
            break;
        }
    } else {
        audio_sequence_task_phase = SOUND_FADE_DONE;
    }
    sound_playback_state.flags00 |= SOUND_SEQUENCE_PLAYING;
    apply_scaled_sound_slot_volume();
    sound_activate_loaded_sequence_slot(sound_playback_state.sequence_slot, 1, 1);
}
