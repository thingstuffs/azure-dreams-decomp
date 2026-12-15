#include "shared/town_handler.h"
#include "shared/town_handler_entries.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"                     /* extern */

/* Initializes the object with default data and resets its state. */
void begin_countdown_initialize_action(TownPlayerRecord *object, ObjectPosition *position, SpriteFrameState *initializationValue) {
    clear_object_velocity((position));
    dispatch_selected_entry_if_nonzero(player_reset_direction_frames, object, initializationValue);
    object->sub_callback = &tick_countdown_and_initialize_object;
    town_action_reset_byte[0] = 0;
    object->timer = 0x18;
}
