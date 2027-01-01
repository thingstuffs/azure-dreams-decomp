#include "common.h"
#include "town/map/effect.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "town/map/state.h"
#include "town/scene/object.h"
#include "town/scene/list_setup.h"

/* When the spawn entry is inactive, unlink the object from the scene and draw lists and mark it for removal. */
void retire_record_when_status_clear(TownObjectRecord *object) {

    if (object->spawn_entry->active == 0) {
        unlink_scene_list_node(&object->collider.head);
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
    }
}
