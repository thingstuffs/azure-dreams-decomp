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
    disabled = SOUND_SELECTION_NONE;
    *pending_selection = disabled;
    return disabled;
}

/* The low nibble of selection indexes a sequence within the current bank. */
enum SequenceIndex {
    SEQUENCE_INDEX_MASK = 0xF, /* Select the sequence within the bank after separating volume and fade bits */
};

/* The copied VAB header exposes VabHdr.mvol at this byte offset. */
enum VabHeaderOffset {
    VAB_MASTER_VOLUME_OFFSET = 0x18, /* Read the bank master volume before adjusting for the sequence selection */
};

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

    if (sound_playback_state.pending_selection == SOUND_SELECTION_NONE) {
        handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
        return;
    }
    is_ready = is_sound_bank_loaded(AUDIO_BANK_SEQUENCE);
    if (!is_ready) {
        sound_playback_state.flags04 |= SOUND_SEQUENCE_WAITS_FOR_BANK;
        return;
    }
    volume_offset = -(((u8)sound_playback_state.pending_selection >> 4) << 1);
    if (copy_sound_slot_info(AUDIO_BANK_SEQUENCE, bank_header) == 0) {
        set_sequence_volume_and_target(bank_header[VAB_MASTER_VOLUME_OFFSET] + volume_offset);
    } else {
        set_sequence_volume_and_target(SEQUENCE_DEFAULT_VOLUME);
    }

    selection = sound_playback_state.pending_selection;
    mode_bits = selection & AUDIO_OPERATION_MASK;
    entry_index = selection & SEQUENCE_INDEX_MASK;
    sound_playback_state.pending_selection = entry_index;
    reverb_depth = selection_reverb_depths[sound_playback_state.bank_index][entry_index];
    if (reverb_depth != 0) {
        set_reverb_depth(reverb_depth, reverb_depth);
    }
    sound_playback_state.sequence_slot = claim_free_sequence_slot(
        audio_selection_record_pointers[sound_playback_state.bank_index][sound_playback_state.pending_selection], AUDIO_BANK_SEQUENCE);
    sound_playback_state.pending_selection = SOUND_SELECTION_NONE;
    sound_playback_state.flags00 &= ~SOUND_SEQUENCE_PAUSED;
    sound_playback_state.flags04 &= ~SOUND_SEQUENCE_WAITS_FOR_BANK;
    if (mode_bits != AUDIO_OP_PLAY) {
        sound_sequence_task.fade_mode = SOUND_FADE_UP;
        sound_sequence_task.fade_level = 0;
        switch (mode_bits) {
        case AUDIO_OP_FADE_IN_FAST:
            sound_sequence_task.fade_in_step = 4;
            break;
        case AUDIO_OP_FADE_IN_SLOW:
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
