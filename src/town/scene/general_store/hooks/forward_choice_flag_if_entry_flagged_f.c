#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

s32 forward_choice_flag_if_entry_flagged_f(SceneObjectSet *first_value, s32 second_value) {
    return apply_choice_flag_if_entry_flagged(first_value, second_value);
}
