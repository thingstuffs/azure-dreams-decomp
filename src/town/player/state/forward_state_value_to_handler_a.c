#include "common.h"
struct TownPlayerRecord;
#include "town/player/state.h"

void initialize_target_and_handler_table(struct TownPlayerRecord *, ObjectPosition *);

/* Forward the state and value to initialize_target_and_handler_table. */
void forward_state_value_to_handler_a(TownPlayerRecord *player, ObjectPosition *position) {
    initialize_target_and_handler_table(player, position);
}
