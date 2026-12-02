#include "common.h"
#include "town/player/action_reset_data.h"
#include "m2c_compat.h"
#include "town/player/state.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"                     /* extern */
extern void D_80098104();


/* Assign the state table, clear the global flag, set the counter to 12, and initialize the target. */
void set_handler_counter_and_clear_flag(TownPlayerRecord *state, ObjectPosition *target) {
    state->sub_callback = &D_80098104;
    town_action_reset_byte[0] = 0;
    state->timer = 0xC;
    clear_object_velocity((target));
}
