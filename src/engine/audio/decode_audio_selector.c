#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/audio/sequence_control.h"

/* Decode a packed selector and dispatch its index and offset if its code is available. */
void start_or_stop_effect_voices(s32 selector) {
    s16 selected_code;
    s16 saved_selector;
    s32 dispatch_code;
    s32 entry_index;
    s32 entry_offset;

    saved_selector = selector;
    switch (selector & 0xF00) {
    case 0x500:
        selected_code = 1;
        break;
    case 0x600:
        selected_code = 2;
        break;
    case 0x700:
        selected_code = 3;
        break;
    case 0x800:
        selected_code = 0;
        break;
    default:
        selected_code = 1;
        break;
    }
    dispatch_code = selected_code;

    if (is_sound_bank_loaded(dispatch_code) != 0) {
        entry_index = (dispatch_code << 8) | ((saved_selector & 0xFF) >> 4);
        entry_offset = ((saved_selector & 0xF) << 0xA) + 0x1C00;
        if (dispatch_code == 0) {
            entry_index += 0x10;
        }
        if (saved_selector & 0x1000) {
            stop_matching_effect_voices(entry_index, entry_offset);
            return;
        }
        start_scaled_effect_voices(entry_index, entry_offset);
    }
}

/* Empty; no call or pointer to it was found. */
void func_800555FC(void) {
}

/* Empty; no call or pointer to it was found. */
void func_80055604(void) {
}

/* Stops the voices selected by the incoming packed key and channel. */
void stop_matching_effect_voices(s32 packed_key, s32 packed_channel)
{
    audio_stop_matching_effect_voices(packed_key, packed_channel);
}
