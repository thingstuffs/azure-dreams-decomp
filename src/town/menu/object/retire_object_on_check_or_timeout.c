#include "common.h"
#include "shared/object_node.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "town/menu/object.h"
#include "town/menu.h"
#include "engine/node.h"

/* Removes the object when its timer runs out, or once its spawn flag or the window rules it out. */
void retire_object_on_check_or_timeout(TownObjectRecord *object, ObjectPosition *position) {
    TownSpawnEntry *spawn_entry;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
    } else {
        object->timer--;
        if (object->timer > 0) {
            return;
        }
    }

    unlink_node_if_registered(object);
    NODE_MARK_REMOVE(object);
}
