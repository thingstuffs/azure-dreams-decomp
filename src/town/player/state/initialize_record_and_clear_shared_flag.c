#include "common.h"
#include "town/player/action_reset_data.h"

#include "town/player/action_initializers.h"
#include "town/player/state.h"

/* Initializes the record handler and count, then clears town_action_reset_byte. */
void initialize_record_and_clear_shared_flag(TownPlayerRecord *primary_value, ObjectPosition *secondary_value, struct SpriteFrameState *sprite) {
    init_tick_countdown_record(primary_value, secondary_value, sprite);
    town_action_reset_byte[0] = 0;
}
