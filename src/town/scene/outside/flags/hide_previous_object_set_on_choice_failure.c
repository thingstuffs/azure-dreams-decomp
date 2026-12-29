#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/scene/object.h"

/* Hides the object set before the given one when the check of the given set returns zero; returns the check's
 * result. */
s32 hide_previous_object_set_on_choice_failure(SceneObjectSet *set, s32 entry_index) {
    s32 query_result;

    query_result = apply_choice_flag_if_entry_flagged(set, entry_index);
    if (query_result == 0) {
        set[-1].flags |= OBJECT_SET_HIDDEN;
    }
    return query_result;
}
