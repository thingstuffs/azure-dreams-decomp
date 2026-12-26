#include "shared/town_root.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"




/* Returns the place of the first carried item of this kind and id, or -1. */
s32 find_carried_item_index(s32 item_kind, s32 item_id) {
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
        if (entry->kind == item_kind && entry->subtype == item_id) {
            result = entry_index;
            break;
        }
    }
    return result;
}
