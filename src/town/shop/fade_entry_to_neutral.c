#include "common.h"
#include "town.h"
#include "town/shop.h"

/* arg0 is a sub-object pointer into a larger entity struct; the callback
 * function pointer lives at absolute offset 0x10 (== arg0 - 0x10), matching
 * the sibling install-callback idiom (w_8004ED5C.c, w_80048D60.c). Field
 * accesses stay offsets off arg0 directly (no separate base pointer) so the
 * compiler doesn't materialize an extra address-computation instruction. */

/* Update the sub-object, clamp its color channels to neutral, and switch callbacks at the threshold. */
#include "town/shop_callbacks_api.h"

void fade_entry_to_neutral(void *sub_object)
{
    u8 *sub_object_bytes = sub_object;

    ease_rgb_to_neutral_gray(sub_object);
    if (*(sub_object_bytes + 0x24) >= 0x7D) {
        *(sub_object_bytes + 0x24) = 0x80;
        *(sub_object_bytes + 0x25) = 0x80;
        *(sub_object_bytes + 0x26) = 0x80;
        *(void (**)(void *))(sub_object_bytes - 0x10) = update_entry_resources_and_brightness;
    }
    update_entry_resources_and_brightness(sub_object);
}
