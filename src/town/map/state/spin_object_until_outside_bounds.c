#include "common.h"
#include "shared/direction.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "town/map/state.h"
#include "town/map/effect.h"
#include "town/menu.h"

/* Clear the object's linked flag and mark completion, or advance its wrapped angle. */
void update_map_effect_angle_or_remove(TownObjectRecord *object, ObjectPosition *position) {
    TownSpawnEntry *spawn_entry;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    object->work_66 += object->work_97;
    object->work_66 %= ANGLE_FULL_TURN;
}
