#include "script_symbols.h"
#include "town/scene/flags/bitmap_test.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Returns the indexed flag's bit mask, with indices 0 and 1 returning themselves. */
s32 test_event_flag_bit(s32 flagIndex) {
    s32 wordIndex;
    s32 result;
    TownResourceContext *flagState;
    s32 flagWord;

    if (flagIndex != snf_false) {
        if (flagIndex != snf_truth) {
            flagState = town_scene_root;
            wordIndex = flagIndex / 32;
            flagWord = flagState->event_flags[wordIndex];
            result = 1 << (flagIndex - wordIndex * 32);
            result &= flagWord;
            return result;
        }
        result = 1;
        return result;
    }
    result = 0;

    return result;
}
