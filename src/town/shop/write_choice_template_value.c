#include "sdk/libc.h"
#include "town/shop.h"
#include "town/shop/slot_resource_updates_g00621.h"

/* Color the selected storage menu part using the template color at entry_index minus two. */
void set_storage_choice_color(StorageMenuObject *menu, s32 entry_index) {
    s32 colors[4];

    memcpy(colors, &storage_choice_template_values, sizeof(colors));
    menu->parts[entry_index]->position->color.word = colors[entry_index - STORAGE_CHOICE_CROSS];
}
