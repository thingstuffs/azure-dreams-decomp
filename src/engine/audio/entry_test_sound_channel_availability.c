#include "common.h"
#include "engine/audio.h"
#include "slus.h"

/* Stops effect voices of sound banks 1 to 3, for each bank that is loaded and not still loading, over 48 program and
 * note pairs. */
void stop_effect_voices_of_loaded_banks(void) {
    s16 lookup[4] = { 1, 2, 3 };
    s32 slot, entry_index;
    s32 slot_group, note_pitch;
    s16 bank_slot;
    s32 bank_program;

    for (slot = 0; slot < 0x30; slot++) {
        entry_index = 0;
        slot_group = (u32)(slot & 0xFF) >> 4;
        note_pitch = ((slot & 0xF) << 10) + 0x1C00;
inner:
        bank_slot = lookup[entry_index];
        bank_program = ((bank_slot << 8) & 0xFF00) | slot_group;
        if (bank_slot == 0) {
            bank_program += 0x10;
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
