#include "common.h"
struct TownPlayerRecord;
#include "m2c_compat.h"
#include "town/player/state.h"

void initialize_target_and_handler_table(struct TownPlayerRecord *, ObjectPosition *);                            /* extern */

/* Forward the state and value to initialize_target_and_handler_table. */
void forward_state_value_to_handler_a(TownPlayerRecord *state, ObjectPosition *position) {
    initialize_target_and_handler_table(state, position);
}
