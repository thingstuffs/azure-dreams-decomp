#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Calls func_80019928 with first_value, second_value. */
s32 forward_context_value_to_handler_b(SceneObjectSet *first_value, s32 second_value) {
    return process_checked_entry(first_value, second_value);
}
