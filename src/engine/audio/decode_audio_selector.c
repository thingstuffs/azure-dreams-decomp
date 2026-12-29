#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/audio/sequence_control.h"

/* Decode the packed sound selector and skip unloaded banks. Stop matching effect voices if bit 0x1000 is set,
 * otherwise start them. */
void start_or_stop_effect_voices(s32 selector) {
    s16 selected_bank;
    s16 saved_selector;
    s32 bank_slot;
    s32 bank_program;
    s32 note_pitch;

    saved_selector = selector;
    switch (selector & 0xF00) {
    case 0x500:
        selected_bank = 1;
        break;
    case 0x600:
        selected_bank = 2;
        break;
    case 0x700:
        selected_bank = 3;
        break;
    case 0x800:
        selected_bank = 0;
        break;
    default:
        selected_bank = 1;
        break;
    }
    bank_slot = selected_bank;

    if (is_sound_bank_loaded(bank_slot) != 0) {
        bank_program = (bank_slot << 8) | ((saved_selector & 0xFF) >> 4);
        note_pitch = ((saved_selector & 0xF) << 0xA) + 0x1C00;
        if (bank_slot == 0) {
            bank_program += 0x10;
        }
        if (saved_selector & 0x1000) {
            stop_matching_effect_voices(bank_program, note_pitch);
            return;
        }
        start_scaled_effect_voices(bank_program, note_pitch);
    }
}

/* Empty; no call or pointer to it was found. */
void func_800555FC(void) {
}

/* Empty; no call or pointer to it was found. */
void func_80055604(void) {
}

/* Stops the active effect voices on channels 16 and up that play the given bank, program and note. */
void stop_matching_effect_voices(s32 packed_key, s32 packed_channel)
{
    audio_stop_matching_effect_voices(packed_key, packed_channel);
}
