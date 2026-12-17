#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Calls func_80019928 with first_value, second_value. */
void forward_context_value_to_handler_b(TownObjectSet *first_value, s32 second_value) {
    process_checked_entry(first_value, second_value);
}
