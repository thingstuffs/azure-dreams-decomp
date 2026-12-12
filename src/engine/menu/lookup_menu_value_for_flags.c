#include "common.h"
#include "engine/menu.h"

/* Returns the first command list whose mask overlaps the flags, or zero if none match. */
struct SpritePartTexture *lookup_menu_value_for_flags(s32 flags) {
    struct SpritePartTexture *result = 0;
    s32 entry_index = 0;
    MenuPanelStyle *entry = menu_mask_value_records;

    for (; entry_index < 13; entry_index++, entry++) {
        if (entry->mask & flags) {
            result = entry->commands;
            break;
        }
    }
    return result;
}
