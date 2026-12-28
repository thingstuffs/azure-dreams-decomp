#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/player/object.h"

/* If the bounds check fails, deactivates the object's spawn entry, unlinks the object and marks it for removal; else
 * runs its state callback. */
void retire_object_on_check_or_call_handler(TownObjectRecord *object, ObjectPosition *position, s32 callback_data) {
    TownSpawnEntry *spawn_entry;
    TownStateHandler callback;

    if (classify_object_by_spawn_flags_and_window(object, position) != 0) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    callback = object->state_callback;
    if (callback != 0) {
        callback(object, position, callback_data);
    }
}
