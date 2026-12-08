/* Recovered retail twin. */
#include "common.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/position_handlers.h"



/* Selects countdown_handler_direction_frames and installs D_80091CE0 with action count 1. */
#include "town/player/action_initializers.h"

void init_countdown_handler_action(TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(&countdown_handler_direction_frames, record, sprite);
    record->action_callback = invoke_handler_when_countdown_expires;
    record->timer = 1;
}
