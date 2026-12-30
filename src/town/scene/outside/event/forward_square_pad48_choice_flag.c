#include "town/scene/record_actions.h"
#include "town/scene/entry_requests.h"
#include "town/scene/event.h"
#include "town/scene.h"

s32 forward_square_pad48_choice_flag(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
