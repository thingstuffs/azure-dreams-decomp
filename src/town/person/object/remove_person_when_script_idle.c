#include "common.h"
#include "engine/script.h"
#include "town/person/object.h"
#include "town/scene/object.h"
#include "shared/object_flags.h"
#include "town/scene/list_setup.h"

/* Unlink the person and request removal when no script or map change is pending. */
void remove_person_when_script_idle(TownObjectRecord *object) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        unlink_scene_list_node(&object->collider.head);
        NODE_MARK_REMOVE(object);
    }
}
