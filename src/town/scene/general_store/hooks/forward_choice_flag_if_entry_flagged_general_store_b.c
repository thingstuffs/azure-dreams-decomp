#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

s32 forward_choice_flag_if_entry_flagged_general_store_b(SceneObjectSet *input_a, s32 input_b) {
    return apply_choice_flag_if_entry_flagged(input_a, input_b);
}
