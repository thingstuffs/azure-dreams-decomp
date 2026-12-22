#include "common.h"
#include "engine/audio.h"
#include "slus.h"

/* Decode a packed selector and dispatch its index and offset if its code is available. */
void decode_audio_selector(s32 selector) {
    /* type_bits is a separate s32 copy of selector on purpose; the simpler form does not match. */
    s32 type_bits = selector;
    s16 selected_code;
    s16 saved_selector;
    s32 dispatch_code;
    s32 entry_index;
    s32 entry_offset;

    saved_selector = type_bits;
    type_bits = type_bits & 0xF00;
    switch (type_bits) {
    case 0x500: /* BYTES: case 0x500 (the dispatcher sends 0x500 to 0x800 here) shares default to match the original; any label below 0x600 would do. */
    default:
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
    }
    dispatch_code = selected_code;

    if (test_sound_channel_availability(dispatch_code) != 0) {
        entry_index = (dispatch_code << 8) | ((u32)(saved_selector & 0xFF) >> 4);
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
