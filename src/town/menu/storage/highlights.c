#include "common.h"
#include "sdk/libc.h"
#include "town.h"
#include "town/menu/storage/button_highlights.h"
#include "town/menu/storage/item_transfer_menu.h"
#include "town/shop.h"
#include "town/shop_callbacks_api.h"

/* Highlights of the storage menu: the button that was pressed, the active side of the pair, and the menu as it lights
 * up.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Color the selected storage menu part using the template color at entry_index minus two. */
void set_storage_choice_color(StorageMenuObject *menu, s32 entry_index) {
    s32 colors[4];

    memcpy(colors, &storage_choice_template_values, sizeof(colors));
    menu->parts[entry_index]->position->color.word = colors[entry_index - STORAGE_CHOICE_CROSS];
}

/* Apply the preset color to the storage menu choice selected by the button press. */
void apply_input_choice_value(StorageMenuObject *menu) {
    s32 entry_index;

    entry_index = select_choice_from_input_flags(menu);
    if (entry_index != STORAGE_CHOICE_NONE) {
        set_storage_choice_color(menu, entry_index);
    }
}

/* Keep part 0 at neutral brightness when the carried list is active and part 1 otherwise. Dim the other member of the pair. */
static void set_paired_entry_brightness(StorageMenuObject *menu) {
    ItemMenuPart *bright_entry;
    ItemMenuPart *dim_entry;
    SpriteColor *bright;
    SpriteColor *dim;

    if (menu->owner_body->active_list == ITEM_MOVE_MENU_ITEMS) {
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

/* Update the choice buttons, then highlight the active side. */
void update_storage_menu_highlights(StorageMenuObject *menu) {
    apply_input_choice_value(menu);
    fade_choice_slot_colors(menu);
    set_paired_entry_brightness(menu);
}

/* Eases the menu toward neutral gray while running update_storage_menu_highlights, which then becomes its update. */
void fade_entry_to_neutral(StorageMenuObject *menu) {
    ease_rgb_to_neutral_gray(menu);
    if (menu->display.fields.color.c.r >= 0x7D) {
        menu->display.fields.color.c.r = COLOR_NEUTRAL_LEVEL;
        menu->display.fields.color.c.g = COLOR_NEUTRAL_LEVEL;
        menu->display.fields.color.c.b = COLOR_NEUTRAL_LEVEL;
        NODE_HEADER(menu)->update_callback = update_storage_menu_highlights;
    }
    update_storage_menu_highlights(menu);
}
