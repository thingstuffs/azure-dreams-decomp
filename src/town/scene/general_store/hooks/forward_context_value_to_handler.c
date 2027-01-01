#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

s32 forward_choice_flag_if_entry_flagged_general_store_f(SceneObjectSet *first_arg, s32 second_arg) {
    return apply_choice_flag_if_entry_flagged(first_arg, second_arg);
}
