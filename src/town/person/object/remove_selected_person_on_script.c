#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/script.h"
#include "town/person/object.h"
#include "town/scene/object.h"
#include "town/scene/list_setup.h"

/* Unlink the person and request removal when a script or map change is pending and the player has selected them. */
void remove_selected_person_on_script(TownObjectRecord *object) {
    if ((is_runtime_script_or_map_change_pending() != 0) && (is_person_selected_for_player_action(object) != 0)) {
        unlink_scene_list_node(&object->collider.head);
        NODE_MARK_REMOVE(object);
    }
}
