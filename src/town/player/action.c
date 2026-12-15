#include "shared/town_handler.h"
#include "town/player/init_movement_action.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/position_handlers.h"

#include "shared/sprite_frame_state.h"

/* Reset and initialize the record with its handler and a count of six. */
void init_movement_action(TownPlayerRecord *record, struct ObjectPosition *unused, SpriteFrameState *sprite) {
    store_input_angle(record);
    dispatch_selected_entry_if_nonzero(movement_action_direction_frames, record, sprite);
    record->action_callback = &update_actor_movement_actions;
    record->timer = 6;
}
