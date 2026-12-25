#include "town.h"
#include "town/shop.h"
#include "town/shop_callbacks_api.h"

/* Switch to the regular choice update when the display reaches neutral gray. */
void fade_entry_to_neutral(StorageMenuObject *menu)
{
    ease_rgb_to_neutral_gray(menu);
    if (menu->display.color.c.r >= 0x7D) {
        menu->display.color.c.r = COLOR_NEUTRAL_LEVEL;
        menu->display.color.c.g = COLOR_NEUTRAL_LEVEL;
        menu->display.color.c.b = COLOR_NEUTRAL_LEVEL;
        NODE_HEADER(menu)->update_callback = update_entry_resources_and_brightness;
    }
    update_entry_resources_and_brightness(menu);
}
