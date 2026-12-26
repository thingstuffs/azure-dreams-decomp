#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Calls func_80019928 with first_arg, second_arg. */
s32 forward_context_value_to_handler_d(SceneObjectSet *first_arg, s32 second_arg) {
    return process_checked_entry(first_arg, second_arg);
}
