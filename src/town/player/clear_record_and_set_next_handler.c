#include "town/player/position_handlers.h"
#include "town/player/record.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"


/* Stops the town player; the next update puts the player on the ground and back into the standing animation. */
void stop_player_before_ground_refresh(TownPlayerRecord *player, ObjectPosition *position) {
    clear_object_velocity((position));
    player->sub_callback = &refresh_object_position_and_initialize;
}
