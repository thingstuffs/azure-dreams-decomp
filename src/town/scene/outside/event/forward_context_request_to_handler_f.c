#include "town/scene/record_actions.h"
#include "town.h"
#include "town/scene.h"

s32 forward_context_request_to_handler_f(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_unblocked(set, entry_index);
}
