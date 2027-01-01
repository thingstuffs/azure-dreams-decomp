#include "town/scene/record_actions.h"
#include "town/scene/entry_requests.h"
#include "town/scene.h"

s32 forward_unblocked_choice_g(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_unblocked(set, entry_index);
}
