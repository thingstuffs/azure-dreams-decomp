#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"                     /* extern */
#include "town/player/record.h"

/* Initialize the object's data and state, then run the setup callback. */
void initialize_object_and_reset_value(TownPlayerRecord *object, ObjectPosition *setupArgument, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(reset_countdown_direction_frames, object, sprite);
    object->sub_callback = &tick_countdown_and_reset_value;
    town_action_reset_byte[0] = 0;
    object->timer = 0x15;
    clear_object_velocity((setupArgument));
    object->facing = 0;
}
