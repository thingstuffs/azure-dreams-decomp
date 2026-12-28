#include "common.h"
#include "town/shop.h"

/* Processes the entry when its lookup returns a valid index. */
void apply_input_choice_value(StorageMenuObject *menu) {
    s32 entry_index;

    entry_index = select_choice_from_input_flags(menu);
    if (entry_index != -1) {
        set_storage_choice_color(menu, entry_index);
    }
}
