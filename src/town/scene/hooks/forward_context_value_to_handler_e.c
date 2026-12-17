#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Calls func_80019928 with first_input, second_input. */
void forward_context_value_to_handler_e(TownObjectSet *first_input, s32 second_input) {
    process_checked_entry(first_input, second_input);
}
