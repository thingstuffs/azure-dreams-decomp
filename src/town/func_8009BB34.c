/* Recovered retail twin. */
#include "common.h"
#include "town/player/action_reset_data.h"
#include "town/player/object_initialization_g00546.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/data.h"
#include "town/player/action_initializers.h"
#include "town/player.h"

void init_four_tick_target_action(TownPlayerRecord *object, ObjectPosition *motion_context, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(&player_event_handler_entries, object, sprite);
    town_action_reset_byte[0] = 0;
    object->sub_callback = &tick_countdown_and_initialize_target;
    object->timer = 4;
    clear_object_velocity((motion_context));
}
