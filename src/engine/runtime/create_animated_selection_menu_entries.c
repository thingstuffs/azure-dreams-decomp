#include "common.h"

#include "engine/effect.h"
#include "engine/runtime.h"
#include "slus/data.h"

#include "dungeon/menu_cache.h"

/* Initializes items using the selected table row, then activates and updates the state. */
s32 create_animated_selection_menu_entries(AnimatedSelectionMenuBody *menu) {
    AnimatedSelectionEntry *entry;
    s32 item_index;
    u8 position;

    for (item_index = 0; item_index < menu->count; item_index++) {
        position = selection_menu_animation_keys[menu->selected_index][item_index];
        entry = (AnimatedSelectionEntry *)allocate_menu_entry_object(menu->actors[item_index], item_index, 0x18,
                               position * 0xC - 0x40,
                               position * 0x1E + 0x200);
        menu->entries[item_index] = entry;
        if (entry == 0) {
            return 0;
        }
    }

    menu->transition_tick = 1;
    menu->transition_frames = 1;
    reorder_selection_menu_entries(menu);
    return 1;
}
