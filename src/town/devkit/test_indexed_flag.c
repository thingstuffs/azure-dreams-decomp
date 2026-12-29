#include "common.h"
#include "town/shop/state.h"
#include "town/devkit.h"

/* Tests an indexed flag, treating indices zero and one as constant results. */
s32 test_indexed_flag(s32 flag_index) {
    if (flag_index != DEVKIT_ALWAYS_CLEAR) {
        if (flag_index != DEVKIT_ALWAYS_SET) {
            s32 word_index = flag_index / 32;

            return devkit_scene_overlay_work.flag_words[word_index] & (1 << (flag_index % 32));
        }
        return 1;
    }
    return 0;
}
