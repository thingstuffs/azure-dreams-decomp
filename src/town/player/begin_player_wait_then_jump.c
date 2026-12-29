#include "shared/town_handler.h"
#include "shared/town_handler_entries.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"

/* Stops the player, selects reset frames, clears town_action_reset_byte and sets tick_countdown_and_initialize_object
 * with a timer of 24. */
void begin_player_wait_then_jump(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    clear_object_velocity((position));
    dispatch_selected_entry_if_nonzero(player_reset_direction_frames, player, sprite);
    player->sub_callback = &tick_countdown_and_initialize_object;
    town_action_reset_byte[0] = 0;
    player->timer = 0x18;
}
