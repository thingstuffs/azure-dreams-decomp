#include "common.h"
struct TownPlayerRecord;
#include "town/player.h"
#include "town/player/state.h"

/* Forward the state and value to initialize_target_and_handler_table. */
void forward_state_value_to_handler_a(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    initialize_target_and_handler_table(player, position, sprite);
}
