#include "common.h"
#include "town/shop/state.h"
#include "town/data.h"

/* Tests an indexed flag, treating indices zero and one as constant results. */
s32 test_indexed_flag(s32 flag_index)
{
    s32 value;
    s32 *flag_word;

    if (flag_index != 0) {
        if (flag_index != 1) {
            value = flag_index / 32;
            flag_word = shop_indexed_flag_words[0] + value;
            value <<= 5;
            value = flag_index - value;
            value = 1 << value;
            return value & *flag_word;
        } else {
            s32 zero = 0;
            return zero + 1;
        }
    } else {
        s32 zero = 0;
        return zero;
    }
}
