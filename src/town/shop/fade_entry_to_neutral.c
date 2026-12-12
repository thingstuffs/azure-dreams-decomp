#include "town.h"
#include "town/shop.h"
#include "town/shop_callbacks_api.h"

/* Switch to the regular choice update when the display reaches neutral gray. */
void fade_entry_to_neutral(void *menu)
{
    u8 *bytes = menu;

    ease_rgb_to_neutral_gray(menu);
    if (bytes[0x24] >= 0x7D) {
        bytes[0x24] = 0x80;
        bytes[0x25] = 0x80;
        bytes[0x26] = 0x80;
        NODE_HEADER(menu)->update_callback = update_entry_resources_and_brightness;
    }
    update_entry_resources_and_brightness(menu);
}
