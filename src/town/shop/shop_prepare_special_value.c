#include "common.h"
#include "town/shop.h"
#include "town/devkit.h"
#include "town/shop/state.h"

/* Calls set_indexed_flag with 0x20C and returns the special value word. */
s32 flag_then_read_word(void) {
    set_indexed_flag(0x20C);
    return devkit_special_value;
}
