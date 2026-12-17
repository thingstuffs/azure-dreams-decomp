#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Calls func_80019928 with context, value. */
void forward_context_value_to_handler_c(TownObjectSet *context, s32 value) {
    process_checked_entry(context, value);
}
