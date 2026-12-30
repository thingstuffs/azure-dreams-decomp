#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

u8 *select_first_choice_response(SceneObjectSet *set, s32 type, s32 selection) {
    return update_entry_flags_and_get_response(first_choice_action_position_entries, first_choice_action_position_flags,
                                               set, selection);
}
