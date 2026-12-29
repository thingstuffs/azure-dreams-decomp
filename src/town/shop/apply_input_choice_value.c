#include "common.h"
#include "town/shop.h"

/* Apply the preset color to the storage menu choice selected by the button press. */
void apply_input_choice_value(StorageMenuObject *menu) {
    s32 entry_index;

    entry_index = select_choice_from_input_flags(menu);
    if (entry_index != STORAGE_CHOICE_NONE) {
        set_storage_choice_color(menu, entry_index);
    }
}
