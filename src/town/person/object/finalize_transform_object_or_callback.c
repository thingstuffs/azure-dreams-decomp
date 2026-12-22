#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/person/object.h"
#include "town/scene/object.h"

typedef void (*Callback)(TownObjectRecord *, ObjectPosition *, struct SpriteFrameState *);

/* Clears and flags the object when the check succeeds, or invokes its callback. */
void finalize_transform_object_or_callback(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    Callback callback;
    TownSpawnEntry *spawn_entry;

    if (classify_object_against_bounds(object, position) != 0) {
        unlink_scene_list_node(object);
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
    } else {
        callback = object->state_callback;
        callback(object, position, sprite);
    }
}
