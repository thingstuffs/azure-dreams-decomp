/* Recovered retail twin. */
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"
#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/player.h"
#include "town/player/action_initializers.h"


/*
 * Clears velocity, selects approach_action_handler_table, installs step_x_toward_fixed_target and
 * sets facing to 0x400.
 */
s32 init_record_target_approach(TownPlayerRecord *record, ObjectPosition *position, SpriteFrameState *init_context) {
    s32 result;

    clear_object_velocity((position));
    dispatch_selected_entry_if_nonzero(approach_action_handler_table, record, init_context);
    record->sub_callback = step_x_toward_fixed_target;
    result = 0x400;
    record->facing = result;
    return result;
}
