#include "town/player/position_handlers.h"
#include "town/player/record.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"                     /* extern */


/* Run object setup and assign its next handler. */
void clear_record_and_set_next_handler(TownPlayerRecord *object, ObjectPosition *setup_arg) {
    clear_object_velocity((setup_arg));
    object->sub_callback = &refresh_object_position_and_initialize;
}
