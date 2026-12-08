/* Recovered retail twin. */
#include "common.h"
#include "town/player/action_reset_data.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/data.h"
#include "town/player/action_initializers.h"

/*
 * Selects extended_record_action_direction_frames, clears town_action_reset_byte and entity motion fields, and installs
 * record_action_update_address with count 16.
 */
void init_sixteen_tick_record_action(TownPlayerRecord *object, ObjectPosition *motion_context, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(&extended_record_action_direction_frames, object, sprite);
    town_action_reset_byte[0] = 0;
    object->sub_callback = &record_action_update_address;
    object->timer = 0x10;
    clear_object_velocity((motion_context));
}
