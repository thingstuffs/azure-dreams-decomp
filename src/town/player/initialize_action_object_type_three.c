#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/position_handlers.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"


/* Selects expiring_movement_direction_frames and installs update_movement_and_expire_state with action count 3. */
void initialize_action_object_type_three(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(expiring_movement_direction_frames, player, sprite);
    player->action_callback = update_movement_and_expire_state;
    player->timer = 3;
}
