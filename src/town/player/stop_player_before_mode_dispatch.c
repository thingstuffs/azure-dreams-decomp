#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "town/player.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"


/* Stops the player and sets resume_player_dispatch_on_timeout as the sub-callback. */
void stop_player_before_mode_dispatch(TownPlayerRecord *player, ObjectPosition *position) {
    player->sub_callback = resume_player_dispatch_on_timeout;
    clear_object_velocity((position));
}
