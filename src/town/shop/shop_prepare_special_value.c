#include "common.h"
#include "town/shop.h"
#include "town/devkit.h"
#include "town/shop/state.h"

/* Calls set_indexed_flag with 0x20C and returns the special value word. */
s32 set_flag_and_get_devkit_special_value(void) {
    set_indexed_flag(DEVKIT_SPECIAL_VALUE_READ);
    return devkit_special_value;
}
