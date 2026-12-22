#include "common.h"
#include "shared/object_node.h"
#include "town/map/object_callback.h"
#include "shared/object_flags.h"
#include "town/map.h"
#include "town/menu.h"


/* Runs callbacks unless the object check triggers status clearing and flag updates. */
void run_callbacks_unless_suppressed(TownObjectRecord *body, ObjectPosition *position)
{
    TownRangeEntry *entry = map_active_callbacks;
    TownSpawnEntry *spawn_entry;

    if (classify_object_against_bounds(body, position) != 0) {
        spawn_entry = body->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        NODE_MARK_REMOVE(body);
        return;
    }

    while (entry->callback != 0) {
        entry->callback(entry);
        entry++;
    }
}
