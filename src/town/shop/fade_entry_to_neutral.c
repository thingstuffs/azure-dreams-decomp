#include "town.h"
#include "town/shop.h"
#include "town/shop_callbacks_api.h"

/* Eases the menu toward neutral gray while running update_storage_menu_highlights, which then becomes its update. */
void fade_entry_to_neutral(StorageMenuObject *menu)
{
    ease_rgb_to_neutral_gray(menu);
    if (menu->display.fields.color.c.r >= 0x7D) {
        menu->display.fields.color.c.r = COLOR_NEUTRAL_LEVEL;
        menu->display.fields.color.c.g = COLOR_NEUTRAL_LEVEL;
        menu->display.fields.color.c.b = COLOR_NEUTRAL_LEVEL;
        NODE_HEADER(menu)->update_callback = update_storage_menu_highlights;
    }
    update_storage_menu_highlights(menu);
}
