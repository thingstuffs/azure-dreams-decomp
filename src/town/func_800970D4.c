/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "m2c_compat.h"
#include "shared/town_object.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"
#include "slus.h"
#include "town.h"
#include "town/player/action_initializers.h"
#include "shared/sprite_frame_state.h"
#include "town/player/position.h"


/* Plays the action sound, selects linked_position_direction_frames and installs follow_linked_position_until_timeout with count 0x1E. */
void init_linked_position_action(TownPlayerRecord *record, struct ObjectPosition *unused_position, SpriteFrameState *setup_value) {
    SD_Call(0x500);
    dispatch_selected_entry_if_nonzero(&linked_position_direction_frames, record, setup_value);
    record->action_callback = follow_linked_position_until_timeout;
    record->timer = 0x1E;
}
