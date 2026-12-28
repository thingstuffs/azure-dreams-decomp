#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"

s32 select_based_parameters(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
