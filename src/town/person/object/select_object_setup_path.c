#include "common.h"

#include "engine/script.h"
#include "town/person/object.h"
#include "town/person/object_setup.h"
#include "town/data.h"

/* With a script or map change pending, holds the actor (turned to the player if addressed or the camera target) and
 * returns 1; else 0. */
s32 select_object_setup_path(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        return 0;
    }

    if (is_person_selected_for_player_action(object) != 0 ||
        script_camera_target_slot == object->slot) {
        reset_heading_and_update_object(object, position, sprite);
        return 1;
    }

    initialize_object_handlers(object, position, sprite);
    return 1;
}
