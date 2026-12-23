#include "common.h"
#include "engine/menu.h"

#include "dungeon/menu_cache.h"

/* Finds the resolved target ID's index, returning the count if absent or zero if empty. */
s32 find_resolved_selection_menu_index(AnimatedSelectionMenuBody *menu, s32 requested_id)
{
    ActorRecord *target_actor = get_menu_actor(requested_id);
    s32 id_count = menu->count;
    s32 id_index;

    for (id_index = 0; id_index < id_count; id_index++) {
        if (menu->actors[id_index] == target_actor) {
            return id_index;
        }
    }
    return id_index;
}
