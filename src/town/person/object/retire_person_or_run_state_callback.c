#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/person/object.h"
#include "town/scene/object.h"
#include "town/scene/list_setup.h"

typedef void (*Callback)(TownObjectRecord *, ObjectPosition *, struct SpriteFrameState *);

/* Removes the person once its spawn flag or the window rules it out; otherwise runs its state handler. */
void retire_person_or_run_state_callback(TownObjectRecord *object, ObjectPosition *position,
                                         struct SpriteFrameState *sprite) {
    TownSpawnEntry *spawn_entry;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        unlink_scene_list_node(&object->collider.head);
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
    } else {
        object->state_callback(object, position, sprite);
    }
}
