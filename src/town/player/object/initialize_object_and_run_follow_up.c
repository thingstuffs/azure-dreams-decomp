#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"
#include "town/data.h"

/* Initialize the object, clear the global flag, and invoke the follow-up routine. */
void initialize_object_and_run_follow_up(TownPlayerRecord *object, ObjectPosition *followUpArg, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(town_follow_up_action_direction_frames, object, sprite);
    town_action_reset_byte[0] = 0;
    object->sub_callback = &tick_countdown_and_initialize_record;
    object->timer = 0x15;
    clear_object_velocity((followUpArg));
}
