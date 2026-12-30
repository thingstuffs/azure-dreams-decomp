#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/audio/data.h"
#include "engine/audio/sequence.h"

/* Stops effect voices of sound banks 1 to 3, for each bank that is loaded and not still loading, over 48 program and
 * note pairs. */
void stop_effect_voices_of_loaded_banks(void) {
    s16 bank_slots[4] = { AUDIO_BANK_COMMON, AUDIO_BANK_SCENE, AUDIO_BANK_SPECIAL };
    s32 slot, entry_index;
    s32 slot_group, note_pitch;
    s16 bank_slot;
    s32 bank_program;

    for (slot = 0; slot < 0x30; slot++) {
        entry_index = 0;
        slot_group = (u32)(slot & 0xFF) >> EFFECT_PROGRAM_SHIFT;
        note_pitch = ((slot & EFFECT_NOTE_INDEX_MASK) << EFFECT_PITCH_SHIFT) + EFFECT_BASE_PITCH;
inner:
        bank_slot = bank_slots[entry_index];
        bank_program = ((bank_slot << EFFECT_BANK_SHIFT) & 0xFF00) | slot_group;
        if (bank_slot == AUDIO_BANK_SEQUENCE) {
            bank_program += SEQUENCE_BANK_EFFECT_BASE;
        }
        if (is_sound_bank_loaded(bank_slot) != 0) {
            stop_matching_effect_voices(bank_program, note_pitch);
        }
        entry_index++;
        if (entry_index < 3) {
            goto inner;
        }
    }
}
