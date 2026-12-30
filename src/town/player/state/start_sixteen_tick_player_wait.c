#include "common.h"
#include "town/player/action_reset_data.h"

#include "town/player/action_initializers.h"
#include "town/player/state.h"

/* Stops the town player for 16 ticks and clears town_action_reset_byte. */
void start_sixteen_tick_player_wait(TownPlayerRecord *player, ObjectPosition *position,
                                    struct SpriteFrameState *sprite) {
    init_tick_countdown_record(player, position, sprite);
    town_action_reset_byte[0] = 0;
}
