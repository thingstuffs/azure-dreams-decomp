#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/record.h"

/* Stop the player facing zero, select reset frames and clear town_action_reset_byte. Schedule a quarter turn after
 * 21 ticks. */
void stop_player_and_schedule_quarter_turn(TownPlayerRecord *player, ObjectPosition *position,
                                           struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(reset_countdown_direction_frames, player, sprite);
    player->sub_callback = &face_player_quarter_turn_on_timeout;
    town_action_reset_byte[0] = 0;
    player->timer = 21;
    clear_object_velocity((position));
    player->facing = 0;
}
