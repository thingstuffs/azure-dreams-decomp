#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/scene/object.h"

/* Hides the object set before the given one when the check of the given set returns zero; returns the check's
 * result. */
s32 hide_previous_object_set_on_choice_failure(SceneObjectSet *record_field, s32 query_value) {
    s32 query_result;

    query_result = apply_choice_flag_if_entry_flagged(record_field, query_value);
    if (query_result == 0) {
        record_field[-1].flags |= OBJECT_SET_HIDDEN;
    }
    return query_result;
}
