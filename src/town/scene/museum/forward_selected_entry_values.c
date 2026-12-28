#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "modules/town_ovl_3fe0d0_p00.h"

s32 forward_selected_entry_values(SceneObjectSet *row, s32 entry_index) {
    return apply_choice_flag_if_unblocked(row, entry_index);
}
