#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Calls func_80019928 with first_input, second_input. */
s32 forward_context_value_to_handler_e(SceneObjectSet *first_input, s32 second_input) {
    return process_checked_entry(first_input, second_input);
}
