#include "common.h"
#include "town/player.h"
#include "shared/entity.h"
#include "town/player/scene_action_setup.h"
#include "town/player/state.h"

/* Initializes the data reference and state value. */
void initialize_player_data_reference(TownPlayerRecord *record, ObjectPosition *position) {
    record->sub_callback = &advance_player_state;
    position->velocity_z.v = -10 * 0x10000;
}
