#include "common.h"

#include "town/scene/secondary_object_list_g00528.h"

/* Returns whether the record has attached state with type 1 or 3. */
s32 has_attached_state_type_1_or_3(SceneCollider *collider) {
    SceneCollider *selected;

    selected = collider->selected;
    if (selected == 0) {
        return 0;
    }
    if ((selected->mode == 1) || (selected->mode == 3)) {
        return 1;
    }
    return 0;
}
