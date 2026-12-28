/* Paired entry update and its file-private helper. */
#include "common.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town/shop.h"

/* Gives one of the menu's two parts neutral brightness and dims the other, chosen by the owner's preset. */
static void set_paired_entry_brightness(StorageMenuObject *menu) {
    ItemMenuPart *bright_entry;
    ItemMenuPart *dim_entry;
    SpriteColor *bright;
    SpriteColor *dim;

    if (menu->owner_body->preset == 0) {
        bright_entry = menu->parts[0];
        dim_entry = menu->parts[1];
    } else {
        bright_entry = menu->parts[1];
        dim_entry = menu->parts[0];
    }
    bright = &bright_entry->position->color;
    dim = &dim_entry->position->color;
    bright->c.r = COLOR_NEUTRAL_LEVEL;
    bright->c.g = COLOR_NEUTRAL_LEVEL;
    bright->c.b = COLOR_NEUTRAL_LEVEL;
    dim->c.r = 0x40;
    dim->c.g = 0x40;
    dim->c.b = 0x40;
}

/* Include the public prototypes after the file-private definition to keep its internal linkage. */
#include "town.h"

/* Update the choice buttons, then highlight the active side. */
void update_storage_menu_highlights(StorageMenuObject *menu) {
    apply_input_choice_value(menu);
    fade_choice_slot_colors(menu);
    set_paired_entry_brightness(menu);
}
