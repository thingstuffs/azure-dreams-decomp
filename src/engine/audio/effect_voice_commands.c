/* Start and stop sound effects by bank, program and note. */
#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/audio/sequence_control.h"
#include "engine/audio/data.h"
#include "engine/audio/sequence.h"

/* Decode the packed sound selector and skip unloaded banks. Stop matching effect voices if bit 0x1000 is set,
 * otherwise start them. */
void start_or_stop_effect_voices(s32 selector) {
    s16 selected_bank;
    s16 saved_selector;
    s32 bank_slot;
    s32 bank_program;
    s32 note_pitch;

    saved_selector = selector;
    switch (selector & AUDIO_GROUP_MASK) {
    case AUDIO_GROUP_COMMON_EFFECT:
        selected_bank = AUDIO_BANK_COMMON;
        break;
    case AUDIO_GROUP_SCENE_EFFECT:
        selected_bank = AUDIO_BANK_SCENE;
        break;
    case AUDIO_GROUP_SPECIAL_EFFECT:
        selected_bank = AUDIO_BANK_SPECIAL;
        break;
    case AUDIO_GROUP_SEQUENCE_EFFECT:
        selected_bank = AUDIO_BANK_SEQUENCE;
        break;
    default:
        selected_bank = AUDIO_BANK_COMMON;
        break;
    }
    bank_slot = selected_bank;

    if (is_sound_bank_loaded(bank_slot) != 0) {
        bank_program = (bank_slot << EFFECT_BANK_SHIFT) | ((saved_selector & 0xFF) >> EFFECT_PROGRAM_SHIFT);
        note_pitch = ((saved_selector & EFFECT_NOTE_INDEX_MASK) << EFFECT_PITCH_SHIFT) + EFFECT_BASE_PITCH;
        if (bank_slot == AUDIO_BANK_SEQUENCE) {
            bank_program += SEQUENCE_BANK_EFFECT_BASE;
        }
        if (saved_selector & AUDIO_OP_STOP) {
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
void stop_matching_effect_voices(s32 packed_key, s32 note_pitch) {
    audio_stop_matching_effect_voices(packed_key, note_pitch);
}
