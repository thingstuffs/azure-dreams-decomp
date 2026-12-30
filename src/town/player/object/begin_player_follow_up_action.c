#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"
#include "town/data.h"

/* Select the follow-up action frames, clear town_action_reset_byte, stop the player and set
 * stand_player_after_countdown with a timer of 21. */
void begin_player_follow_up_action(TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(town_follow_up_action_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &stand_player_after_countdown;
    player->timer = 21;
    clear_object_velocity((position));
}
