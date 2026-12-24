#include "common.h"
#include "town/player/action_reset_data.h"
#include "town/player/state.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"


/* Assign the state table, clear the global flag, set the counter to 12, and initialize the target. */
void set_handler_counter_and_clear_flag(TownPlayerRecord *player, ObjectPosition *position) {
    player->sub_callback = tick_countdown_and_initialize_object;
    town_action_reset_byte[0] = 0;
    player->timer = 0xC;
    clear_object_velocity((position));
}
