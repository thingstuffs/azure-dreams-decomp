#include "common.h"
#include "town.h"
#include "town/shop.h"

/* Update the choice buttons, then highlight the active side. */
void update_entry_resources_and_brightness(StorageMenuObject *menu) {
    apply_input_choice_value(menu);
    fade_choice_slot_colors(menu);
    set_paired_entry_brightness(menu);
}
