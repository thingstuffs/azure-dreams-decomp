#include "common.h"

#include "town/system/collision/motion_list_colliders.h"

/* Return true if the selected collider exists and its mode is 1 or 3. */
s32 has_attached_state_type_1_or_3(SceneCollider *collider) {
    SceneCollider *selected;

    selected = collider->selected;
    if (selected == NULL) {
        return 0;
    }
    if ((selected->mode == COLLIDER_SCRIPT) || (selected->mode == COLLIDER_FACE_NO_CARRY)) {
        return 1;
    }
    return 0;
}
