#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/menu.h"

/* scr_func_koya_tamago_pal_ld: puts the target item's amount and its subtype's script word in script variables 0 and
 * 1. */
s32 scr_func_koya_tamago_pal_ld(void) {
    return store_target_item_amount_and_subtype_word(0, 0, 0, 0);
}
