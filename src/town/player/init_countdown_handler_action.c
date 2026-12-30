#include "common.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/position_handlers.h"

/* Selects countdown_handler_direction_frames and sets invoke_handler_when_countdown_expires with the timer at 1. */
#include "town/player/action_initializers.h"

void init_countdown_handler_action(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                   struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(countdown_handler_direction_frames, player, sprite);
    player->action_callback = invoke_handler_when_countdown_expires;
    player->timer = 1;
}
