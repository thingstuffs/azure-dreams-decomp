#include "town/scene/flags/bitmap_test.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Returns the indexed flag's bit mask, with indices 0 and 1 returning themselves. */
s32 test_object_bitmap_bit(s32 flagIndex)
{
    s32 wordIndex;
    s32 result;
    TownResourceContext *flagState;
    u32 *flagWords;
    s32 flagWord;

    if (flagIndex != 0) {
        if (flagIndex != 1) {
            flagState = town_scene_root;
            wordIndex = flagIndex / 32;
            flagWords = flagState->event_flags;
            flagWord = flagWords[wordIndex];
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
