#include "common.h"
#include "town/player/action_reset_data.h"

#include "town/player/action_initializers.h"
#include "town/player/state.h"

/* Initializes the record handler and count, then clears town_action_reset_byte. */
void start_sixteen_tick_player_wait(TownPlayerRecord *primary_value, ObjectPosition *position, struct SpriteFrameState *sprite) {
    init_tick_countdown_record(primary_value, position, sprite);
    town_action_reset_byte[0] = 0;
}
