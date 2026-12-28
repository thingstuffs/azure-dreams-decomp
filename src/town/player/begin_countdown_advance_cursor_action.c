#include "shared/town_handler.h"
#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"
#include "shared/direction.h"

/* Stops the player, selects walk frames facing a quarter turn and sets step_player_x_then_start_y_approach with a timer
 * of 16. */
void start_timed_player_walk_along_x(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    clear_object_velocity((position));
    dispatch_selected_entry_if_nonzero(walk_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &step_player_x_then_start_y_approach;
    player->timer = 0x10;
    player->facing = ANGLE_QUARTER_TURN;
}
