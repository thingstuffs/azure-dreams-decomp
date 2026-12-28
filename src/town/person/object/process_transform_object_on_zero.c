#include "common.h"
#include "engine/script.h"
#include "town/person/object.h"
#include "town/scene/object.h"
#include "shared/object_flags.h"


/* On a zero result, process the object and set its flag and the global flag. */
void remove_person_when_script_idle(TownObjectRecord *object) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        unlink_scene_list_node(object);
        NODE_MARK_REMOVE(object);
    }
}
