#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Calls func_80019928 with context, value. */
s32 forward_context_value_to_handler_c(SceneObjectSet *set, s32 entry_index) {
    return process_checked_entry(set, entry_index);
}
