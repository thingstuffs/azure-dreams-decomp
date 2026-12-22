#include "common.h"

#include "town/scene/secondary_object_list_g00528.h"

/* Returns whether the record has attached state with type 1 or 3. */
s32 has_attached_state_type_1_or_3(SceneCollider *collider) {
    SceneCollider *state;

    state = collider->selected;
    if (state == 0) {
        return 0;
    }
    if ((state->mode == 1) || (state->mode == 3)) {
        return 1;
    }
    return 0;
}
