#include "common.h"
#include "shared/object_node.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "town/menu/object.h"
#include "town/menu.h"
#include "engine/node.h"



/* Finalizes and flags the object when its check succeeds or its countdown expires. */
void retire_object_on_check_or_timeout(TownObjectRecord *object, ObjectPosition *position)
{
    TownSpawnEntry *spawn_entry;
    u16 ticks_left;

    if (classify_object_against_bounds(object, position) != 0) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
    } else {
        ticks_left = object->timer - 1;
        object->timer = ticks_left;
        if ((s16)ticks_left > 0) {
            return;
        }
    }

    unlink_node_if_registered(object);
    NODE_MARK_REMOVE(object);
}
