#include "shared/town_root.h"
#include "common.h"
#include "town/scene/grid_entry_query.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"




/* Return the first entry index matching both bytes, or -1 if none matches. */
s32 find_entry_index_by_grid_bytes(s32 match_byte_1, s32 match_byte_0) {
    s32 result;
    s32 entry_index;
    DungeonItemEntry **entry_slot;
    GameState *list_owner;
    DungeonItemEntry *entry;

    result = -1;
    list_owner = town_scene_root->town_state;
    entry_slot = list_owner->item_list;
    entry_index = 0;
    for (; *entry_slot != 0; entry_slot++, entry_index++) {
        entry = *entry_slot;
        if (entry->kind == match_byte_1 && entry->subtype == match_byte_0) {
            result = entry_index;
            break;
        }
    }
    return result;
}
