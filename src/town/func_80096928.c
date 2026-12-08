/* Recovered retail twin. */
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/position_handlers.h"



/* Selects ground_action_direction_frames and installs update_ground_countdown_action with action count 6. */
void init_threshold_countdown_action(TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(ground_action_direction_frames, record, sprite);
    record->action_callback = update_ground_countdown_action;
    record->timer = 6;
}
