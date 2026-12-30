#include "shared/object_node.h"
#include "common.h"
#include "town/map/object.h"
#include "town/map.h"

/* Creates a map object whose update does nothing. In a further place of this source the update is
 * animate_and_schedule_dungeon_spawn. */
void create_idle_map_object(void) {
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = &noop_map_callback;
    }
}
