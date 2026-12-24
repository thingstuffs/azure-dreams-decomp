#include "common.h"
#include "engine/menu.h"

/* Returns the first command list whose mask overlaps the flags, or zero if none match. */
struct SpritePartTexture *lookup_menu_value_for_flags(s32 flags) {
    struct SpritePartTexture *result = 0;
    s32 entry_index = 0;

    for (; entry_index < 13; entry_index++) {
        if (menu_mask_value_records[entry_index].mask & flags) {
            result = menu_mask_value_records[entry_index].commands;
            break;
        }
    }
    return result;
}
