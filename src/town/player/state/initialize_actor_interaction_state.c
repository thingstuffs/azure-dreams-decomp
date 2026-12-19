#include "common.h"
#include "shared/position_views.h"
#include "town/player/state.h"
#include "town/player.h"




/* Initializes the object's data pointer and sets its initial value to 0x13. */
void install_actor_interaction_handler(TownPlayerRecord *record) {
    record->action_callback = update_actor_interaction_actions;
    record->timer = 0x13;
}
