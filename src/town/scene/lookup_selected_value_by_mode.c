#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/mode_data.h"

extern void *D_80016754[];

/* Returns the selected table value for mode 1, or delegates the lookup for other modes. */
void *lookup_selected_value_by_mode(TownObjectSet *lookupInput, s32 unused, s32 mode) {
    void *result;

    if (mode != 1) {
        result = apply_entry_position(scene_mode_lookup_response_entries, scene_mode_lookup_required_flags, lookupInput, mode);
    } else {
        result = D_80016754[scene_choice_index];
    }
    return result;
}
