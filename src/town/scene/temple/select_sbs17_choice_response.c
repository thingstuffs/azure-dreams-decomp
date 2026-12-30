#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

u8 *select_sbs17_choice_response(SceneObjectSet *set, s32 type, s32 selection) {
    return update_entry_flags_and_get_response(sbs17_choice_position_entries, sbs17_choice_position_flags, set,
                                               selection);
}
