#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"

#include "shared/object_node.h"

/* Selects a result for the object, using its status to choose an override. */
void *select_status_override_result(SceneObjectSet *set, s32 unused, s32 mode)
{
    void *base;
    void *result;

    base = status_override_response_entries;
    result = apply_entry_position(base, status_override_context, set, mode);
    if (resolve_entry_flag(base, set, mode) != 0) {
        if (get_script_flag_mask(set->entry_flag) != 0) {
            result = status_flag_set_response;
        } else {
            result = status_flag_clear_response;
        }
    }
    return result;
}
