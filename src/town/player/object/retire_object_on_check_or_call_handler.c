#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/player/object.h"

/* If spawn flags or the view test rule the object out, deactivate any spawn entry, unlink it from drawing and mark
 * it for removal. Otherwise run its callback if present. */
void retire_object_on_check_or_call_handler(TownObjectRecord *object, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    TownSpawnEntry *spawn_entry;
    TownStateHandler callback;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    callback = object->state_callback;
    if (callback != NULL) {
        callback(object, position, sprite);
    }
}
