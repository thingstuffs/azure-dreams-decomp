#include "common.h"
#include "town/player/action_reset_data.h"
#include "town/player/state.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"


/* Stop the player, clear town_action_reset_byte and set tick_countdown_and_initialize_object with a timer of 12. */
void init_twelve_tick_diagonal_jump_countdown(TownPlayerRecord *player, ObjectPosition *position) {
    player->sub_callback = tick_countdown_and_initialize_object;
    town_action_reset_byte[0] = 0;
    player->timer = 0xC;
    clear_object_velocity((position));
}
