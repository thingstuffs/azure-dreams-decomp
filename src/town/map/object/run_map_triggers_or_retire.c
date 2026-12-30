#include "common.h"
#include "shared/object_node.h"
#include "town/map/object_callback.h"
#include "shared/object_flags.h"
#include "town/map.h"
#include "town/menu.h"

/* Runs the map's range callbacks; if the bounds check fails, deactivates the object's spawn entry and marks it for
 * removal instead. */
void run_map_triggers_or_retire(TownObjectRecord *body, ObjectPosition *position) {
    TownRangeEntry *entry = map_active_callbacks;
    TownSpawnEntry *spawn_entry;

    if (classify_object_by_spawn_flags_and_window(body, position) != TOWN_BOUNDS_KEEP) {
        spawn_entry = body->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        NODE_MARK_REMOVE(body);
        return;
    }

    while (entry->callback != NULL) {
        entry->callback(entry);
        entry++;
    }
}
