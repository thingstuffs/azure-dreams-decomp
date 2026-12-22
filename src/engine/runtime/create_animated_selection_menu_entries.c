#include "common.h"

#include "engine/effect.h"
#include "engine/runtime.h"
#include "slus/data.h"

extern s32 cache_event_handle_value_and_get_id(s32, s32, s32, s32, s32);

/* Initializes items using the selected table row, then activates and updates the state. */
s32 create_animated_selection_menu_entries(AnimatedSelectionMenuBody *menu) {
    s32 item_result;
    s32 item_index;
    u8 position;
    u8 (*table)[3];
    

    item_index = 0;
    if (menu->count > 0) {
        table = selection_menu_animation_keys;

        do {
            position = table[menu->selected_index][item_index];
            item_result = cache_event_handle_value_and_get_id(menu->entry_ids[item_index], item_index, 0x18,
                                   position * 0xC - 0x40,
                                   position * 0x1E + 0x200);
            *(s32 *)&menu->entries[item_index] = item_result;
            if (item_result == 0) {
                return 0;
            }
            item_result = menu->count;
            item_index++;
        } while (item_index < item_result);
    }

    menu->transition_tick = 1;
    menu->transition_frames = 1;
    reorder_selection_menu_entries(menu);
    return 1;
}
